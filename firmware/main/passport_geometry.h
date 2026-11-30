#pragma once

static inline int passport_scroll_after(int position,int remaining,int delta) {
    int limit=position+remaining;
    if(limit<0) limit=0;
    int next=position-delta;
    return next<0?0:next>limit?limit:next;
}

static inline int passport_center_visible(int cell,int offset,int extent,unsigned scale) {
    int visible=(extent*(int)scale+128)/256;
    int leading=(offset*(int)scale+128)/256;
    return (cell-visible)/2-leading;
}
