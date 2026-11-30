#include "reef_core.h"
#include <assert.h>
#include <stdio.h>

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
    reef_mask_t shore=reef_habitat_species(REEF_NEARSHORE);
    reef_mask_t sea=reef_habitat_species(REEF_OPEN_SEA);
    reef_mask_t deep=reef_habitat_species(REEF_DEEP_SEA);
    assert(reef_seen_count(shore)==35 && reef_seen_count(sea)==34 && reef_seen_count(deep)==32);
    for(unsigned id=0;id<REEF_SPECIES;id++) {
        unsigned pools=reef_has(shore,id)+reef_has(sea,id)+reef_has(deep,id);
        assert(pools==(id==13?2u:id==REEF_RETIRED_SPIDER_CRAB?0u:1u));
    }
    assert(!reef_seen_count(reef_habitat_species(REEF_HABITATS)));
    assert(reef_has(shore,96) && reef_has(sea,97) && reef_has(deep,99));
    reef_mask_t retired=legacy_bits(UINT32_C(1)<<REEF_RETIRED_SPIDER_CRAB);
    reef_rotation_t rotation={.last=REEF_NONE};
    reef_mask_t empty={0};
    assert(reef_draw_species(&rotation,retired,retired,empty,0,0)==REEF_NONE);
    reef_mask_t common=legacy_bits(UINT32_C(1)<<3);
    reef_mask_t both=legacy_bits((UINT32_C(1)<<3)|(UINT32_C(1)<<5));
    unsigned common_count=0, rare_count=0, recent_count=0;
    for(unsigned seed=0;seed<4096;seed++) {
        rotation=(reef_rotation_t){.last=REEF_NONE};
        uint8_t id=reef_draw_species(&rotation,sea,both,empty,720,seed);
        common_count+=id==3;
        rare_count+=id==5;
        rotation=(reef_rotation_t){.remaining=sea,.last=3};
        reef_mark(&rotation.remaining,3,false);
        recent_count+=reef_draw_species(&rotation,sea,both,empty,720,seed)==3;
    }
    assert(common_count>rare_count*4 && rare_count>0);
    assert(recent_count>0 && recent_count<common_count);
    assert(reef_draw_species(&rotation,sea,common,empty,720,0)==3);
    assert(reef_seen_count(rotation.remaining)!=0); /* Repeats do not require the rare species first. */

    reef_mask_t squid=legacy_bits((UINT32_C(1)<<20)|1u);
    unsigned day=0, night=0;
    for(unsigned seed=0;seed<4096;seed++) {
        rotation=(reef_rotation_t){.last=REEF_NONE};
        day+=reef_draw_species(&rotation,shore,squid,empty,720,seed)==20;
        rotation=(reef_rotation_t){.last=REEF_NONE};
        night+=reef_draw_species(&rotation,shore,squid,empty,0,seed)==20;
    }
    assert(day>0 && night>day*3);
    reef_mask_t only_coconut={0};
    reef_mark(&only_coconut,100,true);
    assert(reef_draw_species(&rotation,sea,only_coconut,empty,720,0)==100);
    assert(!reef_has(rotation.remaining,100));
    assert(reef_draw_species(&rotation,shore,only_coconut,empty,720,0)==REEF_NONE);
}

static void test_expanded_save(void) {
    _Static_assert(sizeof(reef_saved_v1_t)==16,"old v1 save layout");
    _Static_assert(sizeof(reef_saved_v2_t)==24,"old v2 save layout");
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
    const unsigned high_ids[]={31,32,63,64,95,96,97,99,100};
    for(unsigned i=0;i<sizeof(high_ids)/sizeof(high_ids[0]);i++)
        reef_mark(&reef.saved.discovered,high_ids[i],true);
    reef.saved.discovered.words[3]|=UINT32_C(1)<<31;
    reef_saved_t persisted=reef.saved;
    reef_window_init(&reef,&persisted);
    assert(reef_seen_count(reef.saved.discovered)==11);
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
    assert(reef_catalogue_next_start(80)==84 && reef_catalogue_next_start(84)==0);
    assert(reef_catalogue_adjacent(26,1)==28 && reef_catalogue_adjacent(28,-1)==26);
    assert(reef_catalogue_adjacent(100,1)==0 && reef_catalogue_adjacent(0,-1)==100);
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
    test_camera();
    test_deep_reveal();
    test_encounter_weights();
    const uint32_t open_sea=UINT32_C(1796011200);
    assert(reef_habitat_at(0)==REEF_OPEN_SEA);
    assert(reef_habitat_at(open_sea-1)==REEF_NEARSHORE);
    assert(reef_habitat_at(open_sea)==REEF_OPEN_SEA);
    assert(reef_habitat_at(open_sea+REEF_GAME_DAY_SEC-1)==REEF_OPEN_SEA);
    assert(reef_habitat_at(open_sea+REEF_GAME_DAY_SEC)==REEF_DEEP_SEA);
    assert(reef_habitat_at(open_sea+2*REEF_GAME_DAY_SEC)==REEF_NEARSHORE);
    assert(reef_habitat_at(open_sea+3*REEF_GAME_DAY_SEC)==REEF_OPEN_SEA);

    reef_window_t reef;
    reef_window_init(&reef,NULL);
    assert(reef_window_open(&reef,0,open_sea)==REEF_FIRST);
    assert(reef.saved.habitat==REEF_OPEN_SEA);
    reef_mark(&reef.saved.discovered,0,true);
    reef.saved.visitors=(reef_rotation_t){.remaining={{1u<<3}},.last=3};
    reef_window_close(&reef,100000,open_sea+100);
    assert(reef_window_open(&reef,279999,open_sea+279)==REEF_RESUME);
    reef_window_close(&reef,300000,open_sea+300);
    assert(reef_window_open(&reef,480000,open_sea+480)==REEF_REFRESH);
    assert(reef_has(reef.saved.visitors.remaining,3));
    reef_window_close(&reef,500000,open_sea+REEF_GAME_DAY_SEC-1);
    reef_saved_t on_disk=reef.saved;
    reef_window_init(&reef,&on_disk);
    assert(reef_window_open(&reef,100,open_sea+REEF_GAME_DAY_SEC)==REEF_ROTATE);
    assert(reef.saved.habitat==REEF_DEEP_SEA && !reef_seen_count(reef.saved.visitors.remaining));
    assert(reef_has(reef.saved.discovered,0));
    assert(!reef_window_select_habitat(&reef,open_sea+REEF_GAME_DAY_SEC+1));
    assert(reef_window_select_habitat(&reef,open_sea+2*REEF_GAME_DAY_SEC));
    assert(reef.saved.habitat==REEF_NEARSHORE);
    reef_window_close(&reef,1000,0);
    assert(reef_window_open(&reef,181000,0)==REEF_ROTATE && reef.saved.habitat==REEF_OPEN_SEA);
    assert(reef_has(reef.saved.discovered,0));

    reef_mask_t pair={{(1u<<3)|(1u<<5)}}, large={{1u<<5}};
    unsigned baseline=0, preferred=0;
    for(unsigned seed=0;seed<16000;seed++) {
        reef_rotation_t a={.last=REEF_NONE}, b={.last=REEF_NONE};
        baseline+=reef_draw_silhouette(&a,pair,pair,(reef_mask_t){0},720,seed)==5;
        preferred+=reef_draw_silhouette(&b,pair,pair,large,720,seed)==5;
    }
    assert(preferred>baseline && preferred<baseline*3/2);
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
