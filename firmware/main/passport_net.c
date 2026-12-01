#include "passport_net.h"
#include "chat_store.h"
#include "cJSON.h"
#include "esp_event.h"
#include "esp_crt_bundle.h"
#include "esp_http_client.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_netif_sntp.h"
#include "esp_random.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/task.h"
#include "nvs.h"
#include "nvs_flash.h"
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/time.h>

#define CONNECTED BIT0
#define FAILED BIT1
#define AP_STARTED BIT2

static const char *TAG="passport_setup";
static esp_netif_t *s_ap;
static EventGroupHandle_t s_events;
static bool s_wifi;
static httpd_handle_t s_server;
static atomic_uint s_revision;
static bool s_initialized;
static esp_netif_t *s_sta;
static char s_token[33];
static void event(void *arg, esp_event_base_t base, int32_t id, void *data) {
    (void)arg; (void)data;
    if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) xEventGroupSetBits(s_events, CONNECTED);
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) xEventGroupSetBits(s_events, FAILED);
    if (base == WIFI_EVENT && id == WIFI_EVENT_AP_START) xEventGroupSetBits(s_events, AP_STARTED);
    if (base == WIFI_EVENT && id == WIFI_EVENT_AP_STACONNECTED) ESP_LOGI(TAG,"Setup station associated");
    if (base == IP_EVENT && id == IP_EVENT_AP_STAIPASSIGNED) ESP_LOGI(TAG,"Setup DHCP lease assigned");
}
esp_err_t passport_net_init(void) {
    if(s_initialized) return ESP_OK;
    /* Settings can be the first page opened after boot, before either app uses NVS. */
    esp_err_t e=nvs_flash_init();
    if(e!=ESP_OK) return e;
    e=esp_netif_init();
    if(e!=ESP_OK && e!=ESP_ERR_INVALID_STATE) return e;
    e=esp_event_loop_create_default();
    if(e!=ESP_OK && e!=ESP_ERR_INVALID_STATE) return e;
    if(!s_events) s_events=xEventGroupCreate();
    if(!s_sta) s_sta=esp_netif_create_default_wifi_sta();
    if(!s_ap) s_ap=esp_netif_create_default_wifi_ap();
    if(!s_events || !s_sta || !s_ap) return ESP_ERR_NO_MEM;
    e=esp_event_handler_register(WIFI_EVENT,ESP_EVENT_ANY_ID,event,NULL);
    if(e==ESP_OK) {
        e=esp_event_handler_register(IP_EVENT,ESP_EVENT_ANY_ID,event,NULL);
        if(e!=ESP_OK) esp_event_handler_unregister(WIFI_EVENT,ESP_EVENT_ANY_ID,event);
    }
    s_initialized=e==ESP_OK;
    return e;
}
static bool wifi_valid(const passport_wifi_t *wifi) {
    if(!memchr(wifi->ssid,0,sizeof(wifi->ssid)) || !wifi->ssid[0] ||
       !memchr(wifi->password,0,sizeof(wifi->password))) return false;
    size_t bytes=strlen(wifi->password);
    return bytes==0 || (bytes>=8 && bytes<=63);
}

esp_err_t passport_wifi_load(passport_wifi_t *wifi) {
    memset(wifi,0,sizeof(*wifi));
    esp_err_t e=nvs_flash_init();
    if(e!=ESP_OK) return e;
    nvs_handle_t nvs;
    e=nvs_open("passport_system",NVS_READONLY,&nvs);
    if(e==ESP_OK) {
        size_t bytes=sizeof(*wifi);
        e=nvs_get_blob(nvs,"wifi_v1",wifi,&bytes);
        nvs_close(nvs);
        if(e==ESP_OK) return bytes==sizeof(*wifi) && wifi_valid(wifi)?ESP_OK:ESP_ERR_INVALID_STATE;
    }
    if(e!=ESP_ERR_NVS_NOT_FOUND) return e;
    /* Previously config_v1 stored these exact Wi-Fi bytes before the Ark key/model. */
    struct { passport_wifi_t wifi; char ark[674]; } legacy={0};
    e=nvs_open("passport_chat",NVS_READONLY,&nvs);
    if(e!=ESP_OK) return e;
    size_t bytes=sizeof(legacy);
    e=nvs_get_blob(nvs,"config_v1",&legacy,&bytes);
    nvs_close(nvs);
    if(e==ESP_OK) {
        if(bytes!=sizeof(legacy)) e=ESP_ERR_INVALID_STATE;
        else if(!wifi_valid(&legacy.wifi)) e=ESP_ERR_NVS_NOT_FOUND;
        else *wifi=legacy.wifi;
    }
    explicit_bzero(&legacy,sizeof(legacy));
    return e;
}

esp_err_t passport_wifi_save(const passport_wifi_t *wifi) {
    if(!wifi_valid(wifi)) return ESP_ERR_INVALID_ARG;
    esp_err_t e=nvs_flash_init();
    if(e!=ESP_OK) return e;
    nvs_handle_t nvs;
    e=nvs_open("passport_system",NVS_READWRITE,&nvs);
    if(e!=ESP_OK) return e;
    e=nvs_set_blob(nvs,"wifi_v1",wifi,sizeof(*wifi));
    if(e==ESP_OK) e=nvs_commit(nvs);
    nvs_close(nvs);
    return e;
}

static esp_err_t wifi_init(void) {
    esp_err_t e=passport_net_init();
    if(e!=ESP_OK || s_wifi) return e;
    wifi_init_config_t cfg=WIFI_INIT_CONFIG_DEFAULT();
    e=esp_wifi_init(&cfg);
    if(e==ESP_OK) {
        s_wifi=true;
        e=esp_wifi_set_storage(WIFI_STORAGE_RAM);
        if(e!=ESP_OK) passport_net_stop();
    }
    return e;
}

void passport_net_stop(void) {
    if(!s_wifi) return;
    esp_wifi_stop();
    esp_wifi_deinit();
    s_wifi=false;
}

esp_err_t passport_net_connect(void) {
    passport_wifi_t wifi;
    esp_err_t e=passport_wifi_load(&wifi);
    if(e==ESP_ERR_NVS_NOT_FOUND) return ESP_ERR_NOT_FOUND;
    if(e!=ESP_OK) return e;
    wifi_config_t cfg={0};
    memcpy(cfg.sta.ssid,wifi.ssid,strlen(wifi.ssid));
    memcpy(cfg.sta.password,wifi.password,strlen(wifi.password));
    explicit_bzero(&wifi,sizeof(wifi));
    cfg.sta.pmf_cfg.capable=true;
    e=wifi_init();
    if(e==ESP_OK) {
        xEventGroupClearBits(s_events,CONNECTED|FAILED);
        if((e=esp_wifi_set_mode(WIFI_MODE_STA))==ESP_OK &&
           (e=esp_wifi_set_config(WIFI_IF_STA,&cfg))==ESP_OK &&
           (e=esp_wifi_start())==ESP_OK &&
           (e=esp_wifi_connect())==ESP_OK) {
            EventBits_t bits=xEventGroupWaitBits(s_events,CONNECTED|FAILED,pdTRUE,pdFALSE,pdMS_TO_TICKS(20000));
            if(!(bits&CONNECTED)) e=ESP_ERR_TIMEOUT;
        }
    }
    explicit_bzero(&cfg,sizeof(cfg));
    if(e!=ESP_OK) passport_net_stop();
    return e;
}

esp_err_t passport_net_probe(int *http_status) {
    *http_status=0;
    /* The unauthenticated response proves DNS, TLS, and HTTP reachability. */
    const esp_http_client_config_t config={
        .url="https://ark.cn-beijing.volces.com/api/v3/models",
        .method=HTTP_METHOD_HEAD,
        .timeout_ms=8000,
        .crt_bundle_attach=esp_crt_bundle_attach,
        .disable_auto_redirect=true,
    };
    esp_http_client_handle_t client=esp_http_client_init(&config);
    if(!client) return ESP_ERR_NO_MEM;
    esp_err_t e=esp_http_client_open(client,0);
    if(e==ESP_OK) {
        int64_t headers=esp_http_client_fetch_headers(client);
        *http_status=esp_http_client_get_status_code(client);
        if(headers<0 || *http_status<200 || *http_status>599) e=ESP_ERR_INVALID_RESPONSE;
    }
    esp_http_client_cleanup(client);
    return e;
}

bool passport_clock_valid(void) {
    time_t now=time(NULL);
    return now>=PASSPORT_TIME_MIN && now<PASSPORT_TIME_MAX;
}

esp_err_t passport_clock_set(int64_t epoch) {
    if(epoch<PASSPORT_TIME_MIN || epoch>=PASSPORT_TIME_MAX) return ESP_ERR_INVALID_ARG;
    struct timeval value={.tv_sec=(time_t)epoch};
    return settimeofday(&value,NULL)==0?ESP_OK:ESP_FAIL;
}

esp_err_t passport_clock_sync(void) {
    esp_sntp_config_t sntp=ESP_NETIF_SNTP_DEFAULT_CONFIG_MULTIPLE(2,
        ESP_SNTP_SERVER_LIST("ntp.aliyun.com","pool.ntp.org"));
    esp_err_t e=esp_netif_sntp_init(&sntp);
    if(e!=ESP_OK) return e;
    e=esp_netif_sntp_sync_wait(pdMS_TO_TICKS(15000));
    esp_netif_sntp_deinit();
    return e==ESP_OK && !passport_clock_valid()?ESP_ERR_INVALID_STATE:e;
}

static esp_err_t page(httpd_req_t *r) {
    httpd_resp_set_type(r,"text/html; charset=utf-8");
    httpd_resp_set_hdr(r,"Cache-Control","no-store");
    httpd_resp_set_hdr(r,"X-Content-Type-Options","nosniff");
    httpd_resp_set_hdr(r,"Content-Security-Policy","default-src 'none'; script-src 'unsafe-inline'; style-src 'unsafe-inline'; connect-src 'self'; frame-ancestors 'none'; base-uri 'none'; form-action 'self'");
    const char *start=
        "<!doctype html><meta charset=utf-8><meta name=viewport content='width=device-width,initial-scale=1'>"
        "<title>Passport 设置</title><style>body{color:#edf3f4;background:#111d28;font:16px system-ui;max-width:460px;margin:32px auto;padding:0 18px}"
        "form,section{background:#1b2d3b;border:1px solid #354d5c;border-radius:16px;padding:18px;margin:16px 0}"
        "h2{font-size:19px;margin:0 0 12px}input,button{box-sizing:border-box;width:100%;padding:12px;margin:6px 0 12px;background:#101f2a;color:inherit;border:1px solid #527285;border-radius:8px}"
        "button{background:#275c59}small,p{color:#c4d7d9}label{display:block}output{display:block;min-height:1em}</style>"
        "<h1>Passport 设置</h1><form data-kind=wifi><h2>Wi-Fi</h2><p>填写设备要连接的 2.4 GHz 网络。</p>"
        "<label>Wi-Fi 名称<input name=ssid maxlength=32 required></label><label>Wi-Fi 密码<input name=password type=password maxlength=63 autocomplete=off></label>"
        "<button>保存 Wi-Fi</button><output aria-live=polite></output></form>"
        "<form data-kind=clock><h2>设备时间</h2><p>把这台手机或电脑的当前时间同步到 Passport。</p>"
        "<button>用当前时间校对</button><output aria-live=polite></output></form>"
        "<form data-kind=ark><h2>方舟问答</h2><label>API Key<input name=api_key type=password maxlength=512 required autocomplete=off></label>"
        "<label>模型 ID<input name=model maxlength=160 required value='";
    const char *end=
        "';for(const form of document.forms)form.onsubmit=async e=>{e.preventDefault();const button=form.querySelector('button'),out=form.querySelector('output');"
        "button.disabled=true;const kind=form.dataset.kind;const data={...Object.fromEntries(new FormData(form)),kind,token};"
        "if(kind==='clock')data.epoch=Math.floor(Date.now()/1000);"
        "try{const response=await fetch('/save',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(data)});out.textContent=await response.text();"
        "if(response.ok)for(const item of form.querySelectorAll('input[type=password]'))item.value='';}catch{out.textContent='连接中断，请确认还连着 Passport 热点。'}"
        "finally{button.disabled=false}};</script>";
    const char *chunks[]={start,CHAT_DEFAULT_MODEL,
        "'></label><button>保存方舟配置</button><output aria-live=polite></output></form>"
        "<small>保存后可继续设置。完成后在设备上长按上键关闭热点，再切回日常 Wi-Fi。</small><script>const token='",
        s_token,end};
    for(unsigned i=0;i<sizeof(chunks)/sizeof(chunks[0]);i++) {
        esp_err_t e=httpd_resp_send_chunk(r,chunks[i],HTTPD_RESP_USE_STRLEN);
        if(e!=ESP_OK) return e;
    }
    return httpd_resp_send_chunk(r,NULL,0);
}

static esp_err_t health(httpd_req_t *r) {
    httpd_resp_set_type(r,"text/plain");
    httpd_resp_set_hdr(r,"Cache-Control","no-store");
    return httpd_resp_sendstr(r,"ok\n");
}

static esp_err_t setup_network(esp_netif_ip_info_t *assigned) {
    EventBits_t ready=xEventGroupWaitBits(s_events,AP_STARTED,pdTRUE,pdFALSE,pdMS_TO_TICKS(2500));
    if(!(ready&AP_STARTED)) return ESP_ERR_TIMEOUT;
    for(unsigned attempt=0;attempt<20 && !esp_netif_is_netif_up(s_ap);attempt++)
        vTaskDelay(pdMS_TO_TICKS(50));
    if(!esp_netif_is_netif_up(s_ap)) return ESP_ERR_TIMEOUT;
    esp_err_t e=esp_netif_get_ip_info(s_ap,assigned);
    if(e!=ESP_OK) return e;
    if(!assigned->ip.addr) return ESP_ERR_INVALID_STATE;
    esp_netif_dhcp_status_t dhcp;
    e=esp_netif_dhcps_get_status(s_ap,&dhcp);
    if(e!=ESP_OK) return e;
    return dhcp==ESP_NETIF_DHCP_STARTED?ESP_OK:esp_netif_dhcps_start(s_ap);
}
static bool copy_field(cJSON *obj, const char *name, char *out, size_t cap) {
    cJSON *v = cJSON_GetObjectItemCaseSensitive(obj, name);
    if (!cJSON_IsString(v) || strlen(v->valuestring) >= cap) return false;
    strcpy(out, v->valuestring); return true;
}
static esp_err_t save(httpd_req_t *r) {
    httpd_resp_set_type(r,"text/plain; charset=utf-8");
    httpd_resp_set_hdr(r,"Cache-Control","no-store");
    if(!r->content_len || r->content_len>1400)
        return httpd_resp_send_err(r,HTTPD_400_BAD_REQUEST,"Invalid size");
    char *body=calloc(1,r->content_len+1);
    if(!body) return httpd_resp_send_err(r,HTTPD_500_INTERNAL_SERVER_ERROR,"No memory");
    size_t pos=0;
    while(pos<r->content_len) {
        int n=httpd_req_recv(r,body+pos,r->content_len-pos);
        if(n<=0) {
            explicit_bzero(body,r->content_len+1);
            free(body);
            return ESP_FAIL;
        }
        pos+=n;
    }
    cJSON *obj=memchr(body,0,r->content_len)?NULL:cJSON_ParseWithLengthOpts(body,r->content_len+1,NULL,true);
    explicit_bzero(body,r->content_len+1);
    free(body);
    cJSON *token=cJSON_GetObjectItemCaseSensitive(obj,"token");
    cJSON *kind=cJSON_GetObjectItemCaseSensitive(obj,"kind");
    esp_err_t e=ESP_ERR_INVALID_ARG;
    const char *message="输入有误，请检查后重试。";
    if(cJSON_IsString(token) && strcmp(token->valuestring,s_token)==0 && cJSON_IsString(kind)) {
        if(strcmp(kind->valuestring,"wifi")==0) {
            passport_wifi_t wifi={0};
            if(copy_field(obj,"ssid",wifi.ssid,sizeof(wifi.ssid)) &&
               copy_field(obj,"password",wifi.password,sizeof(wifi.password))) e=passport_wifi_save(&wifi);
            explicit_bzero(&wifi,sizeof(wifi));
            message=e==ESP_OK?"Wi-Fi 已保存。":"Wi-Fi 名称最多 32 字节，密码留空或 8 至 63 字节。";
        } else if(strcmp(kind->valuestring,"ark")==0) {
            chat_config_t config={0};
            if(copy_field(obj,"api_key",config.api_key,sizeof(config.api_key)) &&
               copy_field(obj,"model",config.model,sizeof(config.model))) e=chat_store_config(&config);
            explicit_bzero(&config,sizeof(config));
            message=e==ESP_OK?"方舟配置已保存。":"检查方舟 API Key 和模型 ID。";
        } else if(strcmp(kind->valuestring,"clock")==0) {
            cJSON *value=cJSON_GetObjectItemCaseSensitive(obj,"epoch");
            if(cJSON_IsNumber(value) && value->valuedouble>=PASSPORT_TIME_MIN && value->valuedouble<PASSPORT_TIME_MAX) {
                int64_t epoch=(int64_t)value->valuedouble;
                if(value->valuedouble==(double)epoch) e=passport_clock_set(epoch);
            }
            message=e==ESP_OK?"Passport 时间已校对。":"检查手机或电脑的日期。";
        }
    }
    for(cJSON *field=obj?obj->child:NULL;field;field=field->next)
        if(cJSON_IsString(field)) explicit_bzero(field->valuestring,strlen(field->valuestring));
    cJSON_Delete(obj);
    if(e==ESP_OK) atomic_fetch_add(&s_revision,1);
    else if(e!=ESP_ERR_INVALID_ARG) {
        message="设备无法保存设置，请重试。";
        httpd_resp_set_status(r,"500 Internal Server Error");
    } else httpd_resp_set_status(r,"400 Bad Request");
    return httpd_resp_sendstr(r,message);
}

enum { PORTAL_PASSWORD_LEN=8 };
static void make_portal_password(char password[PORTAL_PASSWORD_LEN+1]) {
    static const char alphabet[]="23456789ABCDEFGHJKLMNPQRSTUVWXYZ";
    _Static_assert(sizeof(alphabet)==33,"Expected 32 characters for uniform selection");
    uint8_t random[PORTAL_PASSWORD_LEN];
    esp_fill_random(random,sizeof(random));
    for(unsigned i=0;i<PORTAL_PASSWORD_LEN;i++) password[i]=alphabet[random[i]&31u];
    password[PORTAL_PASSWORD_LEN]='\0';
}

esp_err_t passport_portal_start(char *info, size_t cap) {
    passport_portal_stop();
    esp_err_t e = wifi_init(); if (e != ESP_OK) return e;
    wifi_config_t cfg = {0};
    char password[PORTAL_PASSWORD_LEN+1], ssid[32];
    snprintf(ssid, sizeof(ssid), "Passport-%04X", (unsigned)(esp_random() & 0xffff));
    make_portal_password(password);
    snprintf(s_token, sizeof(s_token), "%08X%08X%08X%08X", (unsigned)esp_random(), (unsigned)esp_random(), (unsigned)esp_random(), (unsigned)esp_random());
    strcpy((char *)cfg.ap.ssid,ssid);
    strcpy((char *)cfg.ap.password,password);
    cfg.ap.ssid_len = strlen(ssid); cfg.ap.channel = 1; cfg.ap.max_connection = 2;
    cfg.ap.authmode = WIFI_AUTH_WPA2_PSK;
    xEventGroupClearBits(s_events,AP_STARTED);
    if ((e = esp_wifi_set_mode(WIFI_MODE_AP)) != ESP_OK ||
        (e = esp_wifi_set_config(WIFI_IF_AP, &cfg)) != ESP_OK ||
        (e = esp_wifi_start()) != ESP_OK) goto failure;
    esp_netif_ip_info_t assigned;
    if ((e=setup_network(&assigned))!=ESP_OK) goto failure;
    httpd_config_t hc = HTTPD_DEFAULT_CONFIG();
    hc.max_uri_handlers=3;
    hc.stack_size=6144;
    hc.max_open_sockets=3;
    hc.lru_purge_enable=true;
    if ((e = httpd_start(&s_server, &hc)) != ESP_OK) goto failure;
    const httpd_uri_t get={.uri="/",.method=HTTP_GET,.handler=page};
    const httpd_uri_t post={.uri="/save",.method=HTTP_POST,.handler=save};
    const httpd_uri_t status={.uri="/health",.method=HTTP_GET,.handler=health};
    if ((e=httpd_register_uri_handler(s_server,&get))!=ESP_OK ||
        (e=httpd_register_uri_handler(s_server,&post))!=ESP_OK ||
        (e=httpd_register_uri_handler(s_server,&status))!=ESP_OK) goto failure;
    ESP_LOGI(TAG,"Setup AP ready: HTTP " IPSTR " with DHCP",IP2STR(&assigned.ip));
    snprintf(info,cap,"热点 %s\n密码 %s\n浏览器打开\nhttp://" IPSTR,
             ssid,password,IP2STR(&assigned.ip));
    return ESP_OK;
failure:
    ESP_LOGW(TAG,"Setup start failed: %s",esp_err_to_name(e));
    passport_portal_stop();
    return e;
}
void passport_portal_stop(void) {
    if(s_server) {
        httpd_stop(s_server);
        s_server=NULL;
    }
    explicit_bzero(s_token,sizeof(s_token));
    passport_net_stop();
}
unsigned passport_portal_revision(void) { return atomic_load(&s_revision); }
