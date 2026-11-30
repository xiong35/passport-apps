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

int main(void) {
    test_swimming();
    test_camera();
    reef_window_t reef;
    reef_window_init(&reef, NULL);
    assert(reef_window_open(&reef,0,1700000000,0)==REEF_FIRST);
    assert(reef.saved.habitat==0 && reef.saved.region==0);
    assert(reef_region_species(0,0)&1u);
    reef_window_close(&reef,100000,1700000100);
    assert(reef_window_open(&reef,279999,1700000279,0)==REEF_RESUME);
    reef_window_close(&reef,300000,1700000300);
    assert(reef_window_open(&reef,480000,1700000480,0)==REEF_REFRESH);
    reef_window_close(&reef,2000000,1700002000);
    assert(reef_window_open(&reef,2050000,1700002050,0)==REEF_RESUME);
    reef_window_close(&reef,2100000,1700002100);
    reef_saved_t on_disk=reef.saved;
    reef_window_init(&reef,&on_disk);
    assert(reef_window_open(&reef,100,1700002279,0)==REEF_RESUME);
    reef_window_init(&reef,&on_disk);
    assert(reef_window_open(&reef,100,1700002280,0)==REEF_ROTATE);
    assert(reef.saved.habitat==1);
    unsigned seen=3;
    for(unsigned i=0;i<4;i++) {
        int64_t t=2000000LL*(i+1);
        reef_window_close(&reef,t,0);
        assert(reef_window_open(&reef,t+180000,0,0)==REEF_ROTATE);
        unsigned bit=1u<<reef.saved.habitat;
        assert(!(seen&bit)); seen|=bit;
    }
    assert(seen==63 && reef.saved.bag==0);
    reef_window_close(&reef,10000000,0);
    assert(reef_window_open(&reef,10180000,0,5)==REEF_ROTATE);
    assert(reef.saved.habitat!=5 && reef_seen_count(reef.saved.bag)==5);
    uint32_t coverage=0;
    for(unsigned habitat=0;habitat<REEF_HABITATS;habitat++)
        for(unsigned region=0;region<3;region++)coverage|=reef_region_species(habitat,region);
    assert(reef_seen_count(coverage)==REEF_CATALOGUE_COUNT);
    uint32_t crab=UINT32_C(1)<<REEF_RETIRED_SPIDER_CRAB;
    assert(!(coverage&crab) && reef_choose_species(crab,0,0,0,0)==REEF_NONE);
    reef_saved_t old_crab={.discovered=crab|1u|(UINT32_C(1)<<29),.habitat=5,.region=1,.entered_at=1700000000};
    reef_window_init(&reef,&old_crab);
    assert(reef.saved.habitat==5 && reef.saved.region==0 && reef.saved.entered_at==old_crab.entered_at);
    assert(reef.saved.discovered==(old_crab.discovered&~crab));
    assert(reef_next_discovered(crab|(UINT32_C(1)<<28),26,1)==28);
    assert(reef_next_discovered(crab,26,1)==REEF_NONE);
    for(unsigned index=0;index<REEF_CATALOGUE_COUNT;index++) {
        unsigned species=reef_catalogue_id(index);
        assert(species<REEF_SPECIES && species!=REEF_RETIRED_SPIDER_CRAB);
        assert(reef_catalogue_index(species)==index);
    }
    assert(reef_catalogue_id(27)==28 && reef_catalogue_id(28)==29);
    assert(reef_choose_species(0,0,0,0,27)==REEF_NONE);
    assert(reef_choose_species(4,0,0,720,27)==2);
    assert(reef_next_discovered(5,0,1)==2 && reef_next_discovered(5,2,1)==0);
    assert(reef_game_minute(0)==0 && reef_game_minute(720)==0 && reef_game_minute(360)==720);
    puts("Reef core: PASS (re-entry, habitat bag, time, catalogue coverage, group behavior, swim paths, camera)");
}
