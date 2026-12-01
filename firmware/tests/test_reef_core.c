#include "reef_core.h"
#include <stddef.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

static reef_mask_t legacy_bits(uint32_t bits) { return (reef_mask_t){{bits}}; }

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
    reef_member_t calf=reef_group_member(10,REEF_WATER_COLUMN,1,23,1000);
    assert(calf.size<180 && calf.dx>45);
    reef_member_t member=reef_group_member(3,REEF_WATER_COLUMN,1,23,0), later=reef_group_member(3,REEF_WATER_COLUMN,1,23,1000);
    assert(member.size==later.size && (member.dx!=later.dx || member.dy!=later.dy));
}

static void test_edge_timing(void) {
    /* Leave time for the observation loop to sample each boundary. */
    assert(REEF_MAX_QUIET_MS+2*REEF_MAX_EDGE_MS<REEF_MAX_EMPTY_MS);
    for(unsigned id=0;id<REEF_SPECIES;id++) {
        for(unsigned seed=0;seed<100;seed++) {
            unsigned width=264+seed*5;
            reef_swim_t swim=reef_swim(id,(seed<<31)|(seed*UINT32_C(1987)),width);
            unsigned regular_ms=swim.travel*1000u/swim.speed;
            reef_travel_t route=reef_travel(swim,regular_ms);
            assert(route.entry_ms<=REEF_MAX_EDGE_MS && route.total_ms-route.exit_ms<=REEF_MAX_EDGE_MS);
            assert(route.exit_ms-route.entry_ms==regular_ms*(route.exit_progress-route.entry_progress)/1024);
            assert(reef_travel_progress(route,0)==0 && reef_travel_progress(route,route.total_ms)==1024);
            reef_position_t entry=reef_swim_position(swim,reef_travel_progress(route,route.entry_ms),150);
            reef_position_t exit=reef_swim_position(swim,reef_travel_progress(route,route.exit_ms),150);
            assert((swim.leftward?REEF_W-entry.x:entry.x)>=REEF_EDGE_INSET);
            assert((swim.leftward?REEF_W-exit.x:exit.x)>=REEF_W-REEF_EDGE_INSET);
        }
    }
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
    reef_mask_t shore=reef_habitat_species(REEF_NEARSHORE);
    reef_mask_t sea=reef_habitat_species(REEF_OPEN_SEA);
    reef_mask_t deep=reef_habitat_species(REEF_DEEP_SEA);
    assert(reef_seen_count(shore)==39 && reef_seen_count(sea)==36 && reef_seen_count(deep)==33);
    for(unsigned id=0;id<REEF_SPECIES;id++) {
        unsigned pools=reef_has(shore,id)+reef_has(sea,id)+reef_has(deep,id);
        bool shared=id==5 || id==6 || id==7 || id==11 || id==12 || id==13 || id==17;
        assert(pools==(shared?2u:id==REEF_RETIRED_SPIDER_CRAB?0u:1u));
    }
    assert(!reef_seen_count(reef_habitat_species(REEF_HABITATS)));
    assert(reef_has(shore,96) && reef_has(sea,97) && reef_has(deep,99));
    reef_mask_t retired=legacy_bits(UINT32_C(1)<<REEF_RETIRED_SPIDER_CRAB);
    reef_rotation_t rotation={.last=REEF_NONE};
    reef_mask_t empty={0};
    assert(reef_draw_species(&rotation,REEF_NEARSHORE,retired,empty,0,0)==REEF_NONE);
    reef_mask_t common=legacy_bits(UINT32_C(1)<<3);
    reef_mask_t both=legacy_bits((UINT32_C(1)<<3)|(UINT32_C(1)<<5));
    unsigned common_count=0, rare_count=0, recent_count=0;
    for(unsigned seed=0;seed<4096;seed++) {
        rotation=(reef_rotation_t){.last=REEF_NONE};
        uint8_t id=reef_draw_species(&rotation,REEF_OPEN_SEA,both,empty,720,seed*UINT32_C(2654435761));
        common_count+=id==3;
        rare_count+=id==5;
        rotation=(reef_rotation_t){.remaining=sea,.last=3};
        reef_mark(&rotation.remaining,3,false);
        recent_count+=reef_draw_species(&rotation,REEF_OPEN_SEA,both,empty,720,seed*UINT32_C(2654435761))==3;
    }
    assert(common_count>rare_count*4 && rare_count>0);
    assert(recent_count>0 && recent_count<common_count);
    assert(reef_draw_species(&rotation,REEF_OPEN_SEA,common,empty,720,0)==3);
    assert(reef_seen_count(rotation.remaining)!=0); /* Repeats do not require the rare species first. */

    reef_mask_t squid=legacy_bits((UINT32_C(1)<<20)|1u);
    unsigned day=0, night=0;
    for(unsigned seed=0;seed<4096;seed++) {
        rotation=(reef_rotation_t){.last=REEF_NONE};
        day+=reef_draw_species(&rotation,REEF_NEARSHORE,squid,empty,720,seed*UINT32_C(2654435761))==20;
        rotation=(reef_rotation_t){.last=REEF_NONE};
        night+=reef_draw_species(&rotation,REEF_NEARSHORE,squid,empty,0,seed*UINT32_C(2654435761))==20;
    }
    assert(day>0 && night>day*3);
    reef_mask_t only_coconut={0};
    reef_mark(&only_coconut,100,true);
    assert(reef_draw_species(&rotation,REEF_OPEN_SEA,only_coconut,empty,720,0)==100);
    assert(!reef_has(rotation.remaining,100));
    assert(reef_draw_species(&rotation,REEF_NEARSHORE,only_coconut,empty,720,0)==REEF_NONE);

    unsigned cameo=0;
    for(unsigned seed=0;seed<4096;seed++) {
        rotation=(reef_rotation_t){.last=REEF_NONE};
        cameo+=reef_draw_species(&rotation,REEF_DEEP_SEA,deep,empty,720,seed*UINT32_C(2654435761))==REEF_CARTOON_DUO;
    }
    assert(reef_has(deep,REEF_CARTOON_DUO) && cameo>0 && cameo<80);
    assert(!reef_species_bubbles(REEF_CARTOON_DUO));
    assert(reef_species_bubbles(0) && reef_species_bubbles(55) && reef_species_bubbles(96));
    assert(!reef_species_bubbles(10) && !reef_species_bubbles(24) && !reef_species_bubbles(97));
    assert(reef_bubble_diameter(10)<reef_bubble_diameter(80));
    assert(reef_bubble_diameter(80)<reef_bubble_diameter(200));
}

static void test_encounter_plan(void) {
    unsigned totals[6]={0};
    for(unsigned mix=0;mix<25;mix++) {
        for(unsigned roll=0;roll<1000;roll++) {
            unsigned count=reef_plan_visitors(REEF_OPEN_SEA,mix*1000+roll);
            assert(count>=1 && count<=REEF_SLOTS);
            totals[count]++;
        }
    }
    assert(totals[1]==22500 && totals[2]==1875 && totals[3]==425);
    assert(totals[4]==125 && totals[5]==75);
    enum { DRAWS=5*(REEF_MAX_QUIET_MS-4000+1) };
    uint32_t sum=0;
    unsigned immediate=0;
    for(unsigned r=0;r<DRAWS;r++) {
        unsigned quiet=reef_quiet_ms(REEF_DEEP_SEA,r);
        assert(quiet==0 || (quiet>=4000 && quiet<=REEF_MAX_QUIET_MS));
        immediate+=quiet==0;
        sum+=quiet;
    }
    assert(immediate==DRAWS/5 && sum/DRAWS==4800);
    unsigned coral_counts[6]={0};
    for(unsigned mix=0;mix<25;mix++) {
        for(unsigned roll=0;roll<1000;roll++) {
            unsigned count=reef_plan_visitors(REEF_NEARSHORE,mix*1000+roll);
            assert(count>=1 && count<=REEF_SLOTS);
            coral_counts[count]++;
        }
    }
    assert(coral_counts[1]==18000 && coral_counts[2]==5125 && coral_counts[3]==1375);
    assert(coral_counts[4]==400 && coral_counts[5]==100);
    uint32_t coral_sum=0;
    unsigned coral_immediate=0;
    for(unsigned r=0;r<9003;r++) {
        unsigned quiet=reef_quiet_ms(REEF_NEARSHORE,r);
        assert(quiet==0 || (quiet>=2000 && quiet<=5000));
        coral_immediate+=quiet==0;
        coral_sum+=quiet;
    }
    assert(coral_immediate==3001 && coral_sum/9003==2333);
}

static void test_manual_habitat(void) {
    const uint32_t deep_sea=UINT32_C(1796011200);
    reef_window_t reef;
    reef_window_init(&reef,NULL);
    assert(reef_window_open(&reef,0,deep_sea)==REEF_FIRST);
    assert(reef_window_next_habitat(&reef,deep_sea)==REEF_OPEN_SEA);
    assert(reef_window_next_habitat(&reef,deep_sea)==REEF_DEEP_SEA);
    assert(reef.saved.habitat==REEF_NEARSHORE);
    assert(reef_window_select_habitat(&reef,deep_sea) && reef.saved.habitat==REEF_DEEP_SEA);
    reef_window_close(&reef,1000,deep_sea+1);
    assert(reef_window_open(&reef,2000,deep_sea+2)==REEF_RESUME);
    assert(reef_window_target_habitat(&reef,deep_sea+REEF_GAME_DAY_SEC)==REEF_OPEN_SEA);
    assert(reef_window_target_habitat(&reef,deep_sea+3*REEF_GAME_DAY_SEC)==REEF_NEARSHORE);
    assert(reef_window_next_habitat(&reef,0)==REEF_NEARSHORE);
    assert(reef_window_target_habitat(&reef,0)==REEF_NEARSHORE);
    assert(reef_window_target_habitat(&reef,deep_sea-1)==REEF_NEARSHORE);
}

static void test_quiet_encounters(void) {
    unsigned counts[REEF_SPECIES]={0};
    /* One entire cycle of the underlying integer lottery. */
    unsigned period=1;
    /* The first species spans several consecutive tickets. Find the next cycle boundary. */
    while(reef_draw_silhouette(REEF_OPEN_SEA,period)==reef_draw_silhouette(REEF_OPEN_SEA,0)) period++;
    while(reef_draw_silhouette(REEF_OPEN_SEA,period)!=reef_draw_silhouette(REEF_OPEN_SEA,0)) period++;
    for(unsigned r=0;r<period;r++) counts[reef_draw_silhouette(REEF_OPEN_SEA,r)]++;
    assert(counts[3]==16 && counts[5]==3 && counts[97]==3 && counts[100]==2);
    assert(reef_draw_silhouette(REEF_HABITATS,0)==REEF_NONE);

}

static unsigned samples_at(unsigned id,reef_habitat_t habitat,unsigned minute) {
    reef_mask_t pair={0},empty={0};
    reef_mark(&pair,id,true);
    reef_mark(&pair,habitat==REEF_DEEP_SEA?8:habitat==REEF_OPEN_SEA?4:1,true);
    unsigned hits=0;
    for(unsigned i=0;i<5000;i++) {
        reef_rotation_t rotation={.last=REEF_NONE};
        hits+=reef_draw_species(&rotation,habitat,pair,empty,minute,i*UINT32_C(2654435761))==id;
    }
    return hits;
}

static void test_diel_preferences(void) {
    assert(samples_at(36,REEF_NEARSHORE,720)>samples_at(36,REEF_NEARSHORE,0));
    assert(samples_at(31,REEF_NEARSHORE,360)>samples_at(31,REEF_NEARSHORE,720));
    assert(samples_at(41,REEF_NEARSHORE,1080)>samples_at(41,REEF_NEARSHORE,360));
    assert(samples_at(17,REEF_OPEN_SEA,0)>samples_at(17,REEF_OPEN_SEA,720));
    assert(samples_at(17,REEF_DEEP_SEA,0)<samples_at(17,REEF_DEEP_SEA,720));
    assert(samples_at(17,REEF_OPEN_SEA,1440)==samples_at(17,REEF_OPEN_SEA,360));
}

static void test_school_distribution(void) {
    enum { SAMPLES=4096 };
    long sx=0, sy=0, sqx=0, sqy=0;
    unsigned central=0, tails=0;
    for(unsigned seed=0;seed<SAMPLES;seed++) {
        reef_member_t m=reef_group_member(3,REEF_WATER_COLUMN,1,seed,0);
        assert(m.dx>=-68 && m.dx<=68 && m.dy>=-40 && m.dy<=40);
        sx+=m.dx;
        sy+=m.dy;
        sqx+=m.dx*m.dx;
        sqy+=m.dy*m.dy;
        central+=m.dx>=-26 && m.dx<=26;
        tails+=m.dx<-52 || m.dx>52;
    }
    assert(sx>-SAMPLES && sx<SAMPLES && sy>-SAMPLES && sy<SAMPLES);
    assert(sqx/SAMPLES>500 && sqx/SAMPLES<770);
    assert(sqy/SAMPLES>150 && sqy/SAMPLES<280);
    assert(central>SAMPLES*2/3 && central<SAMPLES*4/5);
    assert(tails>100 && tails<300);
}

static void test_water_layer_formations(void) {
    unsigned diagonal=0;
    for(unsigned seed=0;seed<4096;seed++) {
        int sx=0,sy=0,xx=0,yy=0,xy=0;
        for(unsigned i=0;i<5;i++) {
            reef_member_t m=reef_group_member(24,REEF_WATER_COLUMN,i,seed,0);
            sx+=m.dx; sy+=m.dy; xx+=m.dx*m.dx; yy+=m.dy*m.dy; xy+=m.dx*m.dy;
            reef_member_t later=reef_group_member(24,REEF_WATER_COLUMN,i,seed,3000);
            assert(abs(m.dx-later.dx)<=10 && abs(m.dy-later.dy)<=6);
            reef_member_t raft=reef_group_member(64,REEF_SURFACE_BAND,i,seed,3000);
            reef_member_t pig=reef_group_member(88,REEF_BOTTOM_BAND,i,seed,3000);
            assert(abs(raft.dy)<=2 && abs(pig.dy)<=5);
            if(i) assert(abs(raft.dx)>=11 && abs(pig.dx)>=11);
        }
        int64_t cov=5*xy-sx*sy;
        int64_t variance=(int64_t)(5*xx-sx*sx)*(5*yy-sy*sy);
        if(variance>0 && 100*cov*cov>81*variance) diagonal++;
    }
    assert(diagonal<410);
}

static void test_expanded_save(void) {
    _Static_assert(sizeof(reef_saved_v1_t)==16,"old v1 save layout");
    _Static_assert(sizeof(reef_saved_v2_t)==24,"old v2 save layout");
    _Static_assert(offsetof(reef_saved_t,first_game_day)==48,"old v3 save layout");
    reef_saved_v2_t old={
        .discovered=UINT32_C(0xc8000009),.entered_at=1700000000,.left_at=1700000420,
        .visitors={.remaining=9,.last=3},.habitat=REEF_OPEN_SEA,.bag=3,
    };
    reef_saved_t migrated;
    reef_window_t reef;
    reef_saved_migrate_v2(&migrated,&old);
    reef_window_init(&reef,&migrated);
    assert(reef.saved.entered_at==old.entered_at && reef.saved.left_at==old.left_at);
    assert(reef.saved.habitat==REEF_OPEN_SEA && reef.saved.visitors.last==3);
    assert(reef_has(reef.saved.visitors.remaining,3) && !reef_has(reef.saved.visitors.remaining,0));
    assert(reef_seen_count(reef.saved.discovered)==2);
    assert(reef_has(reef.saved.discovered,0) && reef_has(reef.saved.discovered,3));
    const unsigned high_ids[]={31,32,63,64,95,96,97,99,100,REEF_CARTOON_DUO};
    for(unsigned i=0;i<sizeof(high_ids)/sizeof(high_ids[0]);i++)
        reef_mark(&reef.saved.discovered,high_ids[i],true);
    reef.saved.discovered.words[3]|=UINT32_C(1)<<31;
    reef_saved_t persisted=reef.saved;
    reef_window_init(&reef,&persisted);
    assert(reef_seen_count(reef.saved.discovered)==12);
    for(unsigned i=0;i<sizeof(high_ids)/sizeof(high_ids[0]);i++)
        assert(reef_has(reef.saved.discovered,high_ids[i]));
    assert(reef_catalogue_index(96)==95 && reef_catalogue_id(95)==96);
    assert(reef_catalogue_id(99)==100);
}

static void test_catalogue_navigation(void) {
    assert(REEF_GRID_COLUMNS==4 && REEF_GRID_ROWS==4);
    assert(reef_catalogue_start(0,15)==0 && reef_catalogue_start(0,16)==4);
    assert(reef_catalogue_start(8,7)==4 && reef_catalogue_start(8,20)==8);
    assert(reef_catalogue_start(0,99)==84 && reef_catalogue_start(84,0)==0);
    assert(reef_catalogue_next_start(0)==8 && reef_catalogue_next_start(8)==16);
    assert(reef_catalogue_next_start(80)==88 && reef_catalogue_next_start(84)==88);
    assert(reef_catalogue_adjacent(26,1)==28 && reef_catalogue_adjacent(28,-1)==26);
    assert(reef_catalogue_id(100)==REEF_CARTOON_DUO);
    assert(reef_catalogue_start(0,100)==88 && reef_catalogue_next_start(88)==0);
    assert(reef_catalogue_adjacent(REEF_CARTOON_DUO,1)==0 &&
           reef_catalogue_adjacent(0,-1)==REEF_CARTOON_DUO);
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
    test_expanded_save();
    test_swimming();
    test_edge_timing();
    test_camera();
    test_deep_reveal();
    test_encounter_weights();
    test_quiet_encounters();
    test_diel_preferences();
    test_encounter_plan();
    test_manual_habitat();
    test_school_distribution();
    test_water_layer_formations();
    const uint32_t start=UINT32_C(1796011200);
    reef_window_t offline;
    reef_window_init(&offline,NULL);
    assert(reef_window_open(&offline,0,0)==REEF_FIRST);
    assert(offline.saved.habitat==REEF_NEARSHORE && !offline.saved.first_game_day);
    assert(!reef_window_select_habitat(&offline,start+300));
    assert(offline.saved.first_game_day);
    assert(reef_window_target_habitat(&offline,start+REEF_GAME_DAY_SEC-1)==REEF_NEARSHORE);
    assert(reef_window_target_habitat(&offline,start+REEF_GAME_DAY_SEC)==REEF_OPEN_SEA);
    assert(reef_window_target_habitat(&offline,start+2*REEF_GAME_DAY_SEC)==REEF_DEEP_SEA);
    assert(reef_window_target_habitat(&offline,start+3*REEF_GAME_DAY_SEC)==REEF_NEARSHORE);

    reef_window_t reef;
    reef_saved_t upgraded={.habitat=REEF_DEEP_SEA};
    reef_mark(&upgraded.discovered,0,true);
    reef_window_init(&reef,&upgraded);
    assert(reef_window_open(&reef,0,start)==REEF_ROTATE);
    assert(reef.saved.habitat==REEF_NEARSHORE && reef_has(reef.saved.discovered,0));
    reef.saved.visitors=(reef_rotation_t){.remaining={{1u}},.last=0};
    reef_window_close(&reef,100000,start+100);
    assert(reef_window_open(&reef,279999,start+279)==REEF_RESUME);
    reef_window_close(&reef,300000,start+300);
    assert(reef_window_open(&reef,480000,start+480)==REEF_REFRESH);
    assert(reef_has(reef.saved.visitors.remaining,0));
    reef_window_close(&reef,500000,start+REEF_GAME_DAY_SEC-1);
    reef_saved_t on_disk=reef.saved;
    reef_window_init(&reef,&on_disk);
    assert(reef_window_open(&reef,100,start+REEF_GAME_DAY_SEC)==REEF_ROTATE);
    assert(reef.saved.habitat==REEF_OPEN_SEA && !reef_seen_count(reef.saved.visitors.remaining));
    assert(reef_has(reef.saved.discovered,0));
    assert(!reef_window_select_habitat(&reef,start+REEF_GAME_DAY_SEC+1));
    assert(reef_window_select_habitat(&reef,start+2*REEF_GAME_DAY_SEC));
    assert(reef.saved.habitat==REEF_DEEP_SEA);
    reef_window_close(&reef,1000,0);
    assert(reef_window_open(&reef,181000,0)==REEF_REFRESH && reef.saved.habitat==REEF_DEEP_SEA);
    assert(reef_has(reef.saved.discovered,0));

    uint32_t crab=UINT32_C(1)<<REEF_RETIRED_SPIDER_CRAB;
    for(unsigned id=0;id<6;id++) {
        reef_saved_v1_t old={.discovered=crab|1u|(UINT32_C(1)<<29),
            .habitat=id,.region=1,.entered_at=1700000000,.left_at=1700000100,.bag=0x3f};
        reef_saved_t migrated;
        reef_saved_migrate(&migrated,&old);
        reef_window_init(&reef,&migrated);
        assert(reef.saved.habitat==id/2 && reef.saved.entered_at==old.entered_at);
        assert(reef.saved.left_at==old.left_at && reef.saved.discovered.words[0]==(old.discovered&~crab));
        assert(!(reef.saved.bag&(1u<<reef.saved.habitat)));
    }
    for(unsigned index=0;index<REEF_CATALOGUE_COUNT;index++) {
        unsigned species=reef_catalogue_id(index);
        assert(species<REEF_SPECIES && species!=REEF_RETIRED_SPIDER_CRAB);
        assert(reef_catalogue_index(species)==index);
    }
    assert(reef_catalogue_id(27)==28 && reef_catalogue_id(28)==29);
    test_catalogue_navigation();
    assert(reef_game_minute(0)==0 && reef_game_minute(720)==0 && reef_game_minute(360)==720);
    puts("Reef core: PASS (three scenes, save migration, weighted encounters, paging, swimming, camera, deep reveal)");
}
