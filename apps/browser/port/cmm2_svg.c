/* cmm2_svg.c: SVG pictures for the browser (apps/browser), by nanosvg (Mikko Mononen's, zlib licence; pinned in
   make.py, used as it is): parsed, then drawn anti-aliased into a bitmap held by the image cache, as JPEG and PNG
   are (port/cmm2_picture.c). NetSurf's own SVG support (libsvgtiny) draws through the front end's path plotter, which
   the framebuffer front end leaves out. NetSurf's image.c calls svg_init (WITH_NS_SVG); this is it (28 Nov 2026).
     - The size: the SVG's width and height (px, or other units at 96 dpi), else its viewBox's, else 300 x 150 (HTML's
       for a replaced element with none). It is drawn at that size; one larger than SVG_MAX either way is drawn
       smaller, and one smaller than SVG_MIN larger (an icon is often shown larger than it says), the bitmap then
       scaled to the space it is shown in, as any image's is.
     - What nanosvg draws: paths, rect, circle, ellipse, line, polyline, polygon; fills (nonzero and evenodd), strokes
       (width, joins, caps, dashes), opacity; linear and radial gradients; transforms; viewBox and preserveAspectRatio;
       presentation attributes and style="..." attributes. Not drawn: text, embedded images, <use>, CSS in <style>
       elements (classes), masks, clip paths, patterns and filters.
   patches/nanosvg-0001: a unitless gradient coordinate in objectBoundingBox units is a fraction of the box.
   The source is copied for nanosvg (which writes into it), and its memory, parsing and drawing, is the browser's
   own (malloc). MIT License, as Inc/cmm2img.h. */
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define NANOSVG_ALL_COLOR_KEYWORDS             /* (all 147 of SVG's colour names: else orange, say, is grey) */
#define NANOSVG_IMPLEMENTATION
#include "nanosvg.h"
#define NANOSVGRAST_IMPLEMENTATION
#include "nanosvgrast.h"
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
#include "image/svg.h"

#define SVG_MAX 1024                            /* the largest drawing either way (4 bytes a pixel) */
#define SVG_MIN 128                             /* and a small one drawn at least this large */

/* the content's SVG parsed (NULL if it cannot be) */
static NSVGimage *svg_parse(struct content *c) {
    size_t size;
    const char *data = (const char *)content__get_source_data(c, &size);
    NSVGimage *image;
    char *text;
    if(data == NULL || size == 0 || (text = malloc(size + 1)) == NULL) return NULL;
    memcpy(text, data, size);
    text[size] = 0;
    image = nsvgParse(text, "px", 96.0f);
    free(text);
    return image;
}

/* its size as the page sees it, and the scale it is drawn at */
static void svg_size(const NSVGimage *image, int *w, int *h, float *scale) {
    float iw = image->width, ih = image->height, big;
    if(iw <= 0 || ih <= 0) {
        iw = 300;
        ih = 150;
    }
    *w = (int)ceilf(iw);
    *h = (int)ceilf(ih);
    big = iw > ih ? iw : ih;
    *scale = big > SVG_MAX ? SVG_MAX / big : big < SVG_MIN ? SVG_MIN / big : 1.0f;
    if(*scale * (iw < ih ? iw : ih) > SVG_MAX) *scale = SVG_MAX / (iw < ih ? iw : ih);
}

/* the image cache's convert: the SVG drawn into a bitmap */
static struct bitmap *svg_cache_convert(struct content *c) {
    NSVGimage *image = svg_parse(c);
    NSVGrasterizer *rast;
    struct bitmap *bitmap = NULL;
    uint8_t *pixels;
    int w, h, bw, bh;
    float scale;
    if(image == NULL) return NULL;
    svg_size(image, &w, &h, &scale);
    bw = (int)ceilf(w * scale);
    bh = (int)ceilf(h * scale);
    if(bw < 1) bw = 1;
    if(bh < 1) bh = 1;
    if((rast = nsvgCreateRasterizer()) != NULL &&
       (bitmap = guit->bitmap->create(bw, bh, BITMAP_CLEAR)) != NULL) {
        if((pixels = guit->bitmap->get_buffer(bitmap)) != NULL) {
            nsvgRasterize(rast, image, 0, 0, scale, pixels, bw, bh, (int)guit->bitmap->get_rowstride(bitmap));
            bitmap_format_to_client(bitmap, &(bitmap_fmt_t) {.layout = BITMAP_LAYOUT_R8G8B8A8});
            guit->bitmap->modified(bitmap);
        } else {
            guit->bitmap->destroy(bitmap);
            bitmap = NULL;
        }
    }
    if(rast) nsvgDeleteRasterizer(rast);
    nsvgDelete(image);
    return bitmap;
}

/* the data complete: the size, for the layout, and the convert given to the image cache */
static bool svg_convert(struct content *c) {
    NSVGimage *image = svg_parse(c);
    union content_msg_data msg_data;
    int w, h;
    float scale;
    if(image == NULL) {
        msg_data.errordata.errorcode = NSERROR_UNKNOWN;
        msg_data.errordata.errormsg = "Invalid SVG";
        content_broadcast(c, CONTENT_MSG_ERROR, &msg_data);
        return false;
    }
    svg_size(image, &w, &h, &scale);
    nsvgDelete(image);
    c->width = w;
    c->height = h;
    c->size = (size_t)ceilf(w * scale) * (size_t)ceilf(h * scale) * 4;
    image_cache_add(c, NULL, svg_cache_convert);
    content_set_ready(c);
    content_set_done(c);
    content_set_status(c, "");
    return true;
}

static nserror svg_create(const content_handler *handler, lwc_string *imime_type,
                          const struct http_parameter *params, llcache_handle *llcache, const char *fallback_charset,
                          bool quirks, struct content **c) {
    struct content *svg = calloc(1, sizeof(struct content));
    nserror error;
    if(svg == NULL) return NSERROR_NOMEM;
    error = content__init(svg, handler, imime_type, params, llcache, fallback_charset, quirks);
    if(error != NSERROR_OK) {
        free(svg);
        return error;
    }
    *c = svg;
    return NSERROR_OK;
}

static nserror svg_clone(const struct content *old, struct content **newc) {
    struct content *svg = calloc(1, sizeof(struct content));
    nserror error;
    if(svg == NULL) return NSERROR_NOMEM;
    error = content__clone(old, svg);
    if(error != NSERROR_OK) {
        content_destroy(svg);
        return error;
    }
    if((old->status == CONTENT_STATUS_READY || old->status == CONTENT_STATUS_DONE) && !svg_convert(svg)) {
        content_destroy(svg);
        return NSERROR_CLONE_FAILED;
    }
    *newc = svg;
    return NSERROR_OK;
}

static const content_handler svg_content_handler = {
    .create = svg_create,
    .data_complete = svg_convert,
    .destroy = image_cache_destroy,
    .redraw = image_cache_redraw,
    .clone = svg_clone,
    .get_internal = image_cache_get_internal,
    .type = image_cache_content_type,
    .is_opaque = image_cache_is_opaque,
    .no_share = false,
};

static const char *svg_types[] = {"image/svg", "image/svg+xml"};

CONTENT_FACTORY_REGISTER_TYPES(svg, svg_types, svg_content_handler);
