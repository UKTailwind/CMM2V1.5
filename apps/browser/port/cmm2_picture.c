/* cmm2_picture.c: JPEG and PNG for the browser (apps/browser), decoded by the firmware: services version 23,
   picture_info and picture_decode, which are LOAD JPG's decoder (picojpeg, progressive files too) and LOAD PNG's
   (upng). In place of NetSurf's own handlers (content/handlers/image/jpeg.c and png.c) and the libjpeg and libpng
   they needed (28 Nov 2026, Peter: one decoder for MMBasic and the programs): about 110 KB less in browser.app.
   NetSurf's image.c calls nsjpeg_init and nspng_init (WITH_JPEG, WITH_PNG); these are they.
     - A picture is decoded when it is first drawn (the image cache's convert, as jpeg.c did), from the fetched
       data, which the cache keeps. The decoder's memory is the browser's own (malloc: a large block comes from the
       display memory's pool, port/browser_malloc.c), for a progressive JPEG 3 bytes a pixel while it decodes.
     - A JPEG wider or taller than PIC_MAX pixels is decoded at a half, a quarter or an eighth of its size (LOAD JPG's
       scale): its bitmap is 4 bytes a pixel, and the screen shows no more than PIC_MAX across. The content keeps its
       full size for the layout, and the bitmap is drawn scaled to it, as any image is.
     - Not handled (the firmware's decoders do not take them): interlaced or 16-bit PNGs, arithmetic-coded or CMYK
       JPEGs. Such an image is left out of the page, as one that fails to decode was.
   MIT License, as Inc/cmm2img.h. */
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include "utils/utils.h"
#include "utils/log.h"
#include "utils/messages.h"
#include "netsurf/bitmap.h"
#include "content/llcache.h"
#include "content/content.h"
#include "content/content_protected.h"
#include "content/content_factory.h"
#include "desktop/gui_internal.h"
#include "desktop/bitmap.h"
#include "image/image_cache.h"
#include "image/jpeg.h"
#include "image/png.h"
#include "cmm2.h"

#define PIC_MAX 1024                            /* a JPEG larger than this either way is decoded scaled down */

static void *pic_alloc(uint32_t size, void *user) {
    (void)user;
    return malloc(size);
}

static void pic_release(void *p, void *user) {
    (void)user;
    free(p);
}

/* a JPEG's scale: the least of 1, 2, 4 and 8 that brings it within PIC_MAX (a PNG's is always 1) */
static uint32_t pic_scale(const cmm2_picture_info *info) {
    uint32_t s = 1;
    if(info->kind != CMM2_PICTURE_JPEG) return 1;
    while(s < 8 && ((info->width + s - 1) / s > PIC_MAX || (info->height + s - 1) / s > PIC_MAX)) s *= 2;
    return s;
}

/* the picture's size and kind, from the content's data */
static int pic_info(struct content *c, cmm2_picture *p, cmm2_picture_info *info) {
    size_t size;
    memset(p, 0, sizeof(*p));
    p->data = content__get_source_data(c, &size);
    p->size = (uint32_t)size;
    p->alloc = pic_alloc;
    p->release = pic_release;
    if(p->data == NULL || size < 8 || cmm2->version < 23) return -1;
    return cmm2->picture_info(p, info);
}

typedef struct {
    uint8_t *pixels;
    size_t rowstride;
    uint32_t width, height, rows;               /* (rows: how many came) */
} pic_dest;

/* each row into the bitmap, as R, G, B, A (made the front end's layout after: bitmap_format_to_client) */
static int pic_row(void *user, uint32_t y, const uint8_t *rgba, uint32_t width) {
    pic_dest *d = user;
    if(y >= d->height) return 0;
    memcpy(d->pixels + y * d->rowstride, rgba, (width < d->width ? width : d->width) * 4);
    d->rows++;
    return 1;
}

/* the image cache's convert: the bitmap, decoded (NULL if it cannot be) */
static struct bitmap *pic_cache_convert(struct content *c) {
    cmm2_picture p;
    cmm2_picture_info info;
    struct bitmap *bitmap;
    pic_dest d;
    uint32_t scale;
    int r;
    if(pic_info(c, &p, &info) != 0) return NULL;
    scale = pic_scale(&info);
    d.width = (info.width + scale - 1) / scale;
    d.height = (info.height + scale - 1) / scale;
    bitmap = guit->bitmap->create(d.width, d.height,
                                  (info.flags & CMM2_PICTURE_ALPHA) ? BITMAP_CLEAR : (BITMAP_OPAQUE | BITMAP_CLEAR));
    if(bitmap == NULL) return NULL;
    d.pixels = guit->bitmap->get_buffer(bitmap);
    if(d.pixels == NULL) {
        guit->bitmap->destroy(bitmap);
        return NULL;
    }
    d.rowstride = guit->bitmap->get_rowstride(bitmap);
    d.rows = 0;
    p.row = pic_row;
    p.user = &d;
    p.scale = scale;
    r = cmm2->picture_decode(&p);
    if(r != 0) {                                /* (the rows decoded before the error are kept, as libjpeg's were;
                                                   none, as when a progressive file's store had no room: no bitmap) */
        NSLOG(netsurf, INFO, "picture_decode: %d, %s", r, cmm2->io_error());
        if(d.rows == 0) {
            guit->bitmap->destroy(bitmap);
            return NULL;
        }
    }
    bitmap_format_to_client(bitmap, &(bitmap_fmt_t) {.layout = BITMAP_LAYOUT_R8G8B8A8});
    guit->bitmap->modified(bitmap);
    return bitmap;
}

/* the data complete: the size, for the layout, and the convert given to the image cache */
static bool pic_convert(struct content *c) {
    cmm2_picture p;
    cmm2_picture_info info;
    union content_msg_data msg_data;
    uint32_t scale;
    char *title;
    if(pic_info(c, &p, &info) != 0) {
        msg_data.errordata.errorcode = NSERROR_UNKNOWN;
        msg_data.errordata.errormsg = cmm2->version >= 23 ? cmm2->io_error() : "The firmware cannot decode pictures";
        content_broadcast(c, CONTENT_MSG_ERROR, &msg_data);
        return false;
    }
    scale = pic_scale(&info);
    c->width = (int)info.width;
    c->height = (int)info.height;
    c->size = ((info.width + scale - 1) / scale) * ((info.height + scale - 1) / scale) * 4;
    image_cache_add(c, NULL, pic_cache_convert);
    title = messages_get_buff(info.kind == CMM2_PICTURE_JPEG ? "JPEGTitle" : "PNGTitle",
                              nsurl_access_leaf(llcache_handle_get_url(c->llcache)), c->width, c->height);
    if(title != NULL) {
        content__set_title(c, title);
        free(title);
    }
    content_set_ready(c);
    content_set_done(c);
    content_set_status(c, "");
    return true;
}

static nserror pic_create(const content_handler *handler, lwc_string *imime_type,
                          const struct http_parameter *params, llcache_handle *llcache, const char *fallback_charset,
                          bool quirks, struct content **c) {
    struct content *pic = calloc(1, sizeof(struct content));
    nserror error;
    if(pic == NULL) return NSERROR_NOMEM;
    error = content__init(pic, handler, imime_type, params, llcache, fallback_charset, quirks);
    if(error != NSERROR_OK) {
        free(pic);
        return error;
    }
    *c = pic;
    return NSERROR_OK;
}

static nserror pic_clone(const struct content *old, struct content **newc) {
    struct content *pic = calloc(1, sizeof(struct content));
    nserror error;
    if(pic == NULL) return NSERROR_NOMEM;
    error = content__clone(old, pic);
    if(error != NSERROR_OK) {
        content_destroy(pic);
        return error;
    }
    if((old->status == CONTENT_STATUS_READY || old->status == CONTENT_STATUS_DONE) && !pic_convert(pic)) {
        content_destroy(pic);
        return NSERROR_CLONE_FAILED;
    }
    *newc = pic;
    return NSERROR_OK;
}

static const content_handler pic_content_handler = {
    .create = pic_create,
    .data_complete = pic_convert,
    .destroy = image_cache_destroy,
    .redraw = image_cache_redraw,
    .clone = pic_clone,
    .get_internal = image_cache_get_internal,
    .type = image_cache_content_type,
    .is_opaque = image_cache_is_opaque,
    .no_share = false,
};

static const char *nsjpeg_types[] = {"image/jpeg", "image/jpg", "image/pjpeg"};
static const char *nspng_types[] = {"image/png", "image/x-png"};

CONTENT_FACTORY_REGISTER_TYPES(nsjpeg, nsjpeg_types, pic_content_handler);
CONTENT_FACTORY_REGISTER_TYPES(nspng, nspng_types, pic_content_handler);
