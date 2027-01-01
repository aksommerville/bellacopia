#include "game/bellacopia.h"

#define TRAVEL_TIME 0.500 /* enterclock,exitclock */

struct modal_toast {
  struct modal hdr;
  int fld16;
  int itemid;
  double ttl;
  double enterclock;
  double presence; // Computed at each update, per (enterclock,ttl). 0..1=away..ready
  uint8_t itemtile;
  int itemq;
};

#define MODAL ((struct modal_toast*)modal)

/* Cleanup.
 */
 
static void _toast_del(struct modal *modal) {
}

/* goodluck
 */
 
static void toast_update_goodluck(struct modal *modal,double elapsed) {
}

static void toast_render_goodluck(struct modal *modal) {
  int midy=-16+(int)(MODAL->presence*48.0);
  int totalw=96;
  int xlo=(FBW>>1)-(totalw>>1);
  graf_set_image(&g.graf,RID_image_modalbits);
  
  double t=MODAL->ttl*3.0;
  int cloverx=xlo+16;
  graf_set_filter(&g.graf,1);
  graf_decal_rotate(&g.graf,cloverx,midy,0,0,32,sin(t),cos(t),1.0);
  graf_set_filter(&g.graf,0);
  
  int msgx=xlo+32;
  int msgy=midy-8;
  graf_decal(&g.graf,msgx,msgy,32,0,64,16);
}

/* Generic item quantity.
 */
 
static void toast_update_itemq(struct modal *modal,double elapsed) {
}

static void toast_render_itemq(struct modal *modal) {
  int x0=20;
  int y0=FBH+(NS_sys_tilesize>>1)-(int)(MODAL->presence*30.0);
  int y1=y0+NS_sys_tilesize;
  int x1=x0+NS_sys_tilesize;
  int x2=x1+NS_sys_tilesize;
  int x3=x2+NS_sys_tilesize;
  int ymid=y0+8;
  
  graf_set_image(&g.graf,RID_image_pause);
  graf_tile(&g.graf,x0,y0,0xe0,0);
  graf_tile(&g.graf,x1,y0,0xe1,0);
  graf_tile(&g.graf,x2,y0,0xe1,0);
  graf_tile(&g.graf,x3,y0,0xe2,0);
  graf_tile(&g.graf,x0,y1,0xf0,0);
  graf_tile(&g.graf,x1,y1,0xf1,0);
  graf_tile(&g.graf,x2,y1,0xf1,0);
  graf_tile(&g.graf,x3,y1,0xf2,0);
  
  graf_tile(&g.graf,x0+10,ymid,MODAL->itemtile,0);
  
  graf_set_image(&g.graf,RID_image_fonttiles);
  int x=x0+30;
  if (MODAL->itemq>=100) { graf_tile(&g.graf,x,ymid,'0'+(MODAL->itemq/100)%10,0); x+=8; }
  if (MODAL->itemq>=10) { graf_tile(&g.graf,x,ymid,'0'+(MODAL->itemq/10)%10,0); x+=8; }
  graf_tile(&g.graf,x,ymid,'0'+MODAL->itemq%10,0);
}

/* Init.
 */
 
static int _toast_init(struct modal *modal,const void *arg,int argc) {
  modal->opaque=0;
  modal->interactive=0;
  modal->stay_on_top=1;
  MODAL->enterclock=TRAVEL_TIME;
  
  if (arg&&(argc==sizeof(struct modal_args_toast))) {
    const struct modal_args_toast *ARG=arg;
    MODAL->fld16=ARG->fld16;
    MODAL->itemid=ARG->itemid;
  }
  
  /* Message-specific setup.
   */
  switch (MODAL->fld16) {
    case NS_fld16_goodluck: {
        MODAL->ttl=3.0;
      } break;
    case 0: {
        if (MODAL->itemid) {
          MODAL->ttl=2.0;
          const struct item_detail *detail=item_detail_for_itemid(MODAL->itemid);
          if (!detail) goto _unexpected_;
          struct invstore *invstore=store_get_itemid(MODAL->itemid);
          MODAL->itemtile=detail->tileid;
          if (invstore) MODAL->itemq=invstore->quantity;
          else if (detail->fld16) MODAL->itemq=store_get_fld16(detail->fld16);
        } else {
          goto _unexpected_;
        }
      } break;
    default: _unexpected_: {
        fprintf(stderr,"Unexpected params for modal_toast. fld16=%d itemid=%d\n",MODAL->fld16,MODAL->itemid);
        return -1;
      }
  }
  
  return 0;
}

/* Update.
 */
 
static void _toast_update(struct modal *modal,double elapsed) {

  // Unceremoniously defunct when ttl expires.
  if ((MODAL->ttl-=elapsed)<=0.0) {
    modal->defunct=1;
    MODAL->presence=0.0;
    return;
  }
  
  // If the enter clock is running, tick it down. Or if (ttl<TRAVEL_TIME), it's a reverse enterclock. Then compute (presence).
  if (MODAL->enterclock>0.0) {
    MODAL->enterclock-=elapsed;
    MODAL->presence=1.0-MODAL->enterclock/TRAVEL_TIME;
  } else if (MODAL->ttl<TRAVEL_TIME) {
    MODAL->presence=MODAL->ttl/TRAVEL_TIME;
  } else {
    MODAL->presence=1.0;
  }
  if (MODAL->presence<0.0) MODAL->presence=0.0;
  else if (MODAL->presence>1.0) MODAL->presence=1.0;
  
  // Update per message.
  switch (MODAL->fld16) {
    case NS_fld16_goodluck: toast_update_goodluck(modal,elapsed); break;
    case 0: toast_update_itemq(modal,elapsed); break;
  }
}

/* Render.
 * Just dispatch based on message, and short-circuit if offscreen.
 */
 
static void _toast_render(struct modal *modal) {
  if (MODAL->presence<=0.0) return;
  switch (MODAL->fld16) {
    case NS_fld16_goodluck: toast_render_goodluck(modal); break;
    case 0: toast_render_itemq(modal); break;
  }
}

/* Type definition.
 */
 
const struct modal_type modal_type_toast={
  .name="toast",
  .objlen=sizeof(struct modal_toast),
  .del=_toast_del,
  .init=_toast_init,
  .update=_toast_update,
  .render=_toast_render,
};

/* Public fire-and-forget helper.
 */
 
struct modal *modal_toast_itemid(uint8_t itemid) {
  struct modal_args_toast args={
    .itemid=itemid,
  };
  return modal_spawn(&modal_type_toast,&args,sizeof(args));
}
