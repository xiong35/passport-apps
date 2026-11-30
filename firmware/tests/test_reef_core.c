#include "reef_core.h"
#include <assert.h>
#include <stdio.h>

static void test_swimming(void) {
    unsigned max_group[REEF_SPECIES]={0};
    for(unsigned random=0;random<4096;random++) {
        unsigned sardines=reef_group_count(3,720,random);
        assert(random%100<94 ? sardines>=12 && sardines<=REEF_MAX_GROUP : sardines>=3 && sardines<=5);
        unsigned turtles=reef_group_count(13,720,random);
        assert(random%100<24?turtles==2 || turtles==3:turtles==1);
        assert(reef_group_count(14,720,random)==1);
        assert(reef_group_count(10,720,random)==(random%100<13?2u:1u));
        assert(reef_group_count(9,720,random)==1);
        for(unsigned id=0;id<REEF_SPECIES;id++) {
            unsigned count=reef_group_count(id,0,random);
            assert(count>=1 && count<=REEF_MAX_GROUP);
            if(count>max_group[id]) max_group[id]=count;
            if(id==15 || id==20) {
                assert(reef_group_count(id,720,random)==1);
                assert(reef_group_count(id,1440,random)==1);
            }
            reef_swim_t swim=reef_swim(id,random<<16 | random,340);
            assert(swim.speed>0);
            reef_position_t entry=reef_swim_position(swim,0,150);
            reef_position_t early=reef_swim_position(swim,250,150);
            reef_position_t turn=reef_swim_position(swim,510,150);
            reef_position_t exit=reef_swim_position(swim,1024,150);
            assert(entry.leftward==early.leftward && entry.leftward==exit.leftward);
            assert(turn.leftward==(swim.leftward!=(swim.turn || swim.home)));
            assert(swim.leftward?entry.x>early.x && exit.x<0:entry.x<early.x && exit.x>REEF_W);
            assert(entry.y!=reef_swim_position(swim,256/swim.waves,150).y);
        }
    }
    for(unsigned id=0;id<REEF_SPECIES;id++)
        assert((max_group[id]>1)==(reef_group_mode(id)!=REEF_SOLO));
    reef_swim_t sardine=reef_swim(3,0,340), turtle=reef_swim(13,0,340);
    assert(sardine.speed>turtle.speed);
    reef_member_t calf=reef_group_member(10,1,23,1000);
    assert(calf.size<180 && calf.dx>45);
    reef_member_t member=reef_group_member(3,1,23,0), later=reef_group_member(3,1,23,1000);
    assert(member.size==later.size && (member.dx!=later.dx || member.dy!=later.dy));
}

static void test_camera(void) {
    reef_camera_t far={REEF_CENTER_X,REEF_CENTER_Y,REEF_FAR};
    reef_position_t fish={70,130,false}, neighbor={110,150,false};
    reef_camera_t close={fish.x,fish.y,reef_near_zoom(24,12)};
    assert(reef_near_zoom(192,48)<close.zoom);
    reef_position_t focused=reef_project(close,fish,256);
    assert(focused.x==REEF_CENTER_X && focused.y==REEF_CENTER_Y);
    reef_position_t other=reef_project(close,neighbor,256);
    assert(other.x-focused.x>neighbor.x-fish.x && other.y-focused.y>neighbor.y-fish.y);
    reef_position_t silhouette=reef_project(close,neighbor,63);
    assert(silhouette.x<other.x && silhouette.y<other.y);
    reef_camera_t half=reef_camera_blend(far,close,512);
    assert(close.x<half.x && half.x<far.x && far.zoom<half.zoom && half.zoom<close.zoom);
    assert(reef_camera_blend(far,close,0).zoom==far.zoom);
    assert(reef_camera_blend(far,close,1024).zoom==close.zoom);
    for(int zoom=REEF_FAR;zoom<=512;zoom++) {
        reef_camera_t left=reef_camera_fit((reef_camera_t){0,REEF_CENTER_Y,zoom});
        reef_camera_t right=reef_camera_fit((reef_camera_t){REEF_W,REEF_CENTER_Y,zoom});
        for(unsigned depth=63;depth<=256;depth+=193) {
            assert(reef_project(left,(reef_position_t){-5,150,false},depth).x<0);
            assert(reef_project(right,(reef_position_t){REEF_W+5,150,false},depth).x>REEF_W);
        }
    }
}

static void test_encounter_weights(void) {
    uint32_t shore=reef_habitat_species(REEF_NEARSHORE);
    uint32_t sea=reef_habitat_species(REEF_OPEN_SEA);
    uint32_t deep=reef_habitat_species(REEF_DEEP_SEA);
    assert(reef_seen_count(shore)==11 && reef_seen_count(sea)==11 && reef_seen_count(deep)==8);
    assert((shore&sea)==(UINT32_C(1)<<13) && !(deep&(shore|sea)));
    assert(reef_seen_count(shore|sea|deep)==REEF_CATALOGUE_COUNT);
    assert(!reef_habitat_species(REEF_HABITATS));
    uint32_t retired=UINT32_C(1)<<REEF_RETIRED_SPIDER_CRAB;
    reef_rotation_t rotation={.last=REEF_NONE};
    assert(reef_draw_species(&rotation,retired,retired,0,0,0)==REEF_NONE);
    uint32_t common=UINT32_C(1)<<3, rare=UINT32_C(1)<<5;
    unsigned common_count=0, rare_count=0, recent_count=0;
    for(unsigned seed=0;seed<4096;seed++) {
        rotation=(reef_rotation_t){.last=REEF_NONE};
        uint8_t id=reef_draw_species(&rotation,sea,common|rare,0,720,seed);
        common_count+=id==3;
        rare_count+=id==5;
        rotation=(reef_rotation_t){.remaining=sea&~common,.last=3};
        recent_count+=reef_draw_species(&rotation,sea,common|rare,0,720,seed)==3;
    }
    assert(common_count>rare_count*4 && rare_count>0);
    assert(recent_count>0 && recent_count<common_count);
    assert(reef_draw_species(&rotation,sea,common,0,720,0)==3);
    assert(rotation.remaining!=0); /* Repeats do not require the rare species first. */

    uint32_t squid=UINT32_C(1)<<20;
    unsigned day=0, night=0;
    for(unsigned seed=0;seed<4096;seed++) {
        rotation=(reef_rotation_t){.last=REEF_NONE};
        day+=reef_draw_species(&rotation,shore,squid|1u,0,720,seed)==20;
        rotation=(reef_rotation_t){.last=REEF_NONE};
        night+=reef_draw_species(&rotation,shore,squid|1u,0,0,seed)==20;
    }
    assert(day>0 && night>day*3);
}

static void test_deep_reveal(void) {
    const int near_zoom=reef_near_zoom(90,48);
    uint8_t opacity=0;
    for(int zoom=REEF_FAR;zoom<=near_zoom;zoom++) {
        uint8_t next=reef_deep_reveal(opacity,true,zoom,near_zoom,20);
        assert(next>=opacity);
        opacity=next;
    }
    assert(opacity==255);
    assert(reef_deep_reveal(0,false,near_zoom,near_zoom,240)==0);
    assert(reef_deep_reveal(0,true,REEF_FAR,near_zoom,240)==0);
    assert(reef_deep_reveal(0,true,REEF_FAR+24,near_zoom,240)==0);
    assert(reef_deep_reveal(0,true,300,300,240)==255);
    uint8_t faded=reef_deep_reveal(255,false,near_zoom,near_zoom,45);
    assert(faded>0 && faded<255);
    assert(reef_deep_reveal(faded,false,REEF_FAR,REEF_FAR,240)==0);
}

int main(void) {
    test_swimming();
    test_camera();
    test_deep_reveal();
    test_encounter_weights();
    reef_window_t reef;
    reef_window_init(&reef,NULL);
    assert(reef_window_open(&reef,0,1700000000,0)==REEF_FIRST);
    assert(reef.saved.habitat==REEF_NEARSHORE);
    reef_window_close(&reef,100000,1700000100);
    assert(reef_window_open(&reef,279999,1700000279,0)==REEF_RESUME);
    reef.saved.visitors=(reef_rotation_t){.remaining=1u<<2,.last=0};
    reef_window_close(&reef,300000,1700000300);
    assert(reef_window_open(&reef,480000,1700000480,0)==REEF_REFRESH);
    assert(reef.saved.habitat==REEF_NEARSHORE && reef.saved.visitors.remaining==1u<<2);
    reef_window_close(&reef,2000000,1700002000);
    assert(reef_window_open(&reef,2050000,1700002050,0)==REEF_RESUME);
    reef_window_close(&reef,2100000,1700002100);
    reef_saved_t on_disk=reef.saved;
    reef_window_init(&reef,&on_disk);
    assert(reef_window_open(&reef,100,1700002279,0)==REEF_RESUME);
    assert(reef.saved.visitors.remaining==1u<<2);
    reef_window_init(&reef,&on_disk);
    assert(reef_window_open(&reef,100,1700002280,0)==REEF_ROTATE);
    assert(reef.saved.habitat==REEF_OPEN_SEA && !reef.saved.visitors.remaining);
    reef_window_close(&reef,2000000,0);
    assert(reef_window_open(&reef,2180000,0,0)==REEF_ROTATE);
    assert(reef.saved.habitat==REEF_DEEP_SEA && !reef.saved.bag);
    reef_window_close(&reef,4000000,0);
    assert(reef_window_open(&reef,4180000,0,0)==REEF_ROTATE);
    assert(reef.saved.habitat!=REEF_DEEP_SEA && reef_seen_count(reef.saved.bag)==2);

    uint32_t crab=UINT32_C(1)<<REEF_RETIRED_SPIDER_CRAB;
    for(unsigned id=0;id<6;id++) {
        reef_saved_v1_t old={.discovered=crab|1u|(UINT32_C(1)<<29),
            .habitat=id,.region=1,.entered_at=1700000000,.left_at=1700000100,.bag=0x3f};
        reef_saved_t migrated;
        reef_saved_migrate(&migrated,&old);
        reef_window_init(&reef,&migrated);
        assert(reef.saved.habitat==id/2 && reef.saved.entered_at==old.entered_at);
        assert(reef.saved.left_at==old.left_at && reef.saved.discovered==(old.discovered&~crab));
        assert(!(reef.saved.bag&(1u<<reef.saved.habitat)));
    }
    assert(reef_next_discovered(crab|(UINT32_C(1)<<28),26,1)==28);
    assert(reef_next_discovered(crab,26,1)==REEF_NONE);
    for(unsigned index=0;index<REEF_CATALOGUE_COUNT;index++) {
        unsigned species=reef_catalogue_id(index);
        assert(species<REEF_SPECIES && species!=REEF_RETIRED_SPIDER_CRAB);
        assert(reef_catalogue_index(species)==index);
    }
    assert(reef_catalogue_id(27)==28 && reef_catalogue_id(28)==29);
    assert(reef_next_catalogue_page(0)==9 && reef_next_catalogue_page(9)==18);
    assert(reef_next_catalogue_page(18)==27 && reef_next_catalogue_page(27)==0);
    assert(reef_next_catalogue_page(26)==28);
    assert(reef_next_discovered(5,0,1)==2 && reef_next_discovered(5,2,1)==0);
    assert(reef_game_minute(0)==0 && reef_game_minute(720)==0 && reef_game_minute(360)==720);
    puts("Reef core: PASS (three scenes, save migration, weighted encounters, paging, swimming, camera, deep reveal)");
}
