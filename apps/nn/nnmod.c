/* nnmod.c: nn.mod, a USER module that runs neural networks trained on a PC: TinyMaix's INT8 models (.tmdl files), on
   the Colour Maximite 2 (docs/Neural_Net_Plan.md, layer 3, stage A). Built by apps/nn/make.py.

     USER LOAD "A:/nn/nn"
     USER MODEL file$                the model read into the module's memory (any model before it let go)
     USER INFO w, h, c, n            its input's width, height and channels, and its number of outputs
     USER RUN in(), out()            in(): the input, w * h * c floating point numbers in the model's order (the channel
                                     first, then x, then y: DIM in(c - 1, w - 1, h - 1) holds them so), on the scale the
                                     model was trained on (0 to 1 for a picture, usually); out(): n floating point
                                     numbers, the outputs
     USER READ file$, a() [, type [, offset]]
                                     a file of numbers into a numeric array: FLOAT (32-bit, the default), DOUBLE (64-bit)
                                     or BYTE (0 to 255), starting at byte 'offset' (0) of the file
     USER STAT                       the model's layers printed
     USER FREE                       the model let go (USER CLOSE unloads the module, the model with it)
     USER(TIME)                      the last RUN's time in mS: the network alone

   The input is quantised as TinyMaix's model expects: each number divided by the first layer's scale, its zero point
   added, rounded and kept within -128 to 127. The outputs are given back as floats (TinyMaix's dequantised outputs,
   or the output layer's scale and zero point applied here when the model leaves them as integers).

   Ctrl-C stops a RUN between two layers. The model and TinyMaix's buffers are malloc()'s, from the module's heap:
   build.py --heap, 1 MB (make.py), enough for MobileNet v1 0.25 at 128 x 128 (485 KB and 96 KB). The C files of
   TinyMaix (Apache License 2.0, Copyright 2022 Sipeed Technology Co., Ltd.) are built with it as they are. This file is
   the firmware's licence. */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include "cmm2user.h"
#include "tinymaix.h"

static const struct cmm2_basic *B;
static uint8_t *bin;                    /* the model file, in the module's heap */
static tm_mdl_t mdl;                    /* TinyMaix's state for it */
static tm_mat_t in;                     /* the input, at the start of TinyMaix's main buffer */
static int loaded;
static tml_head_t *outh;                /* the output layer */
static int nin, nout;                   /* the input's and the output's numbers */
static double lastms;                   /* the last RUN's time */

uint32_t nn_micros(void) { return (uint32_t)cmm2->micros(); }

static void freemodel(void) {
    if(mdl.main_alloc && mdl.buf) free(mdl.buf);
    if(mdl.subbuf) free(mdl.subbuf);
    if(bin) free(bin);
    memset(&mdl, 0, sizeof(mdl));
    bin = NULL;
    loaded = 0;
}

static char *skip(char *p) { while(*p == ' ') p++; return p; }
static void end_of(char *p) { if(*skip(p)) B->error("Unexpected text: $", skip(p)); }
static void need_model(void) { if(!loaded) B->error("No model: USER MODEL first"); }

/* after each layer: Ctrl-C leaves the RUN there, as a break leaves any command */
static tm_err_t layer_cb(tm_mdl_t *m, tml_head_t *lh) {
    (void)m; (void)lh;
    B->check_abort();
    return TM_OK;
}

static int count(const uint16_t *d) { return (int)d[1] * d[2] * d[3]; }

/* USER MODEL file$ */
static void c_model(char *p) {
    char name[CMM2_STRINGSIZE + 1];
    uint8_t *lb, *end;
    FILE *f;
    long n;
    int i, res;
    strcpy(name, B->get_cstring(p));
    freemodel();
    f = fopen(name, "rb");
    if(f == NULL) B->error("Cannot open $", name);
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    if(n < (long)sizeof(tm_mdlbin_t)) { fclose(f); B->error("$ is not a TinyMaix model", name); }
    bin = malloc(n);
    if(bin == NULL) { fclose(f); B->error("The model needs % KB: more than the module has free", (int)(n / 1024 + 1)); }
    if(fread(bin, 1, n, f) != (size_t)n) { fclose(f); freemodel(); B->error("Cannot read $", name); }
    fclose(f);
    res = tm_load(&mdl, bin, NULL, layer_cb, &in);
    if(res != TM_OK) {
        int kb = (int)((((tm_mdlbin_t *)bin)->buf_size + ((tm_mdlbin_t *)bin)->sub_size) / 1024 + 1);
        freemodel();
        if(res == TM_ERR_MAGIC) B->error("$ is not a TinyMaix model", name);
        if(res == TM_ERR_MDLTYPE) B->error("$ is not an INT8 model: nn.mod runs TinyMaix's INT8 models", name);
        if(res == TM_ERR_OOM) B->error("The model's working memory needs % KB: more than the module has free", kb);
        B->error("TinyMaix could not load the model (error %)", res);
    }
    /* the layers must lie inside the file; the output layer is the one marked so */
    outh = NULL;
    lb = mdl.b->layers_body;
    end = bin + n;
    for(i = 0; i < mdl.b->layer_cnt; i++) {
        tml_head_t *h = (tml_head_t *)lb;
        if(lb + sizeof(tml_head_t) > end || h->size == 0 || lb + h->size > end) { freemodel(); B->error("$ is damaged", name); }
        if(h->is_out) outh = h;
        lb += h->size;
    }
    if(outh == NULL || mdl.b->output_cnt != 1) { freemodel(); B->error("$ must have one output", name); }
    nin = count(mdl.b->in_dims);
    nout = count(outh->out_dims);
    loaded = 1;
}

static void setint(char *v, int n) {
    cmm2_value r;
    memset(&r, 0, sizeof(r));
    r.type = CMM2_T_INT;
    r.i = n;
    B->assign(v, &r);
}

/* USER INFO w, h, c, n */
static void c_info(char *p) {
    char *argv[7];
    int argc;
    need_model();
    B->getargs(&p, 7, ",", argv, &argc);
    if(argc != 7) B->error("Argument count");
    setint(argv[0], mdl.b->in_dims[2]);
    setint(argv[2], mdl.b->in_dims[1]);
    setint(argv[4], mdl.b->in_dims[3]);
    setint(argv[6], nout);
}

/* a whole array of floating point numbers: its data */
static double *floats(char *a, int argno, int mode, int *n) {
    cmm2_var v;
    double *d = B->var(a, mode, &v);
    if(!v.dims || v.type != CMM2_T_NBR) B->error("Argument % must be a floating point array", argno);
    *n = v.elements;
    return d;
}

/* USER RUN in(), out() */
static void c_run(char *p) {
    char *argv[3];
    int argc, n, i, res;
    double *x, *y, s, zp, q;
    uint64_t t0;
    tm_mat_t outs[1];
    tml_head_t *l0;
    need_model();
    B->getargs(&p, 3, ",", argv, &argc);
    if(argc != 3) B->error("Argument count");
    x = floats(argv[0], 1, CMM2_VAR_READ, &n);
    if(n != nin) B->error("The model's input is % numbers; the array has %", nin, n);
    y = floats(argv[2], 2, CMM2_VAR_WRITE, &n);
    if(n != nout) B->error("The model has % outputs; the array has %", nout, n);
    l0 = (tml_head_t *)mdl.b->layers_body;
    s = l0->in_s;
    zp = l0->in_zp;
    for(i = 0; i < nin; i++) {
        q = round(x[i] / s + zp);
        in.data[i] = (mtype_t)(q < -128 ? -128 : q > 127 ? 127 : q);
    }
    t0 = cmm2->micros();
    res = tm_run(&mdl, &in, outs);
    lastms = (double)(cmm2->micros() - t0) / 1000.0;
    if(res != TM_OK) B->error("The model failed: TinyMaix's error %", res);
    if(mdl.b->out_deq)
        for(i = 0; i < nout; i++) y[i] = outs[0].dataf[i];
    else
        for(i = 0; i < nout; i++) y[i] = (double)outh->out_s * ((double)outs[0].data[i] - (double)outh->out_zp);
}

/* USER READ file$, a() [, FLOAT | DOUBLE | BYTE [, offset]] */
static void c_read(char *p) {
    char *argv[7], name[CMM2_STRINGSIZE + 1], *a;
    int argc, size = 4, i, k, done, chunk;
    long offset = 0;
    uint8_t *buf;
    cmm2_var v;
    FILE *f;
    B->getargs(&p, 7, ",", argv, &argc);
    if(argc != 3 && argc != 5 && argc != 7) B->error("Argument count");
    strcpy(name, B->get_cstring(argv[0]));
    a = B->var(argv[2], CMM2_VAR_WRITE, &v);
    if(!v.dims || !(v.type & (CMM2_T_NBR | CMM2_T_INT))) B->error("Argument 2 must be a numeric array");
    if(argc >= 5) {
        if(B->checkstring(argv[4], "FLOAT")) size = 4;
        else if(B->checkstring(argv[4], "DOUBLE")) size = 8;
        else if(B->checkstring(argv[4], "BYTE")) size = 1;
        else B->error("The type is FLOAT, DOUBLE or BYTE");
    }
    if(argc == 7) offset = (long)B->get_integer(argv[6]);
    if(offset < 0) B->error("The offset cannot be negative");
    buf = B->temp(4096);
    f = fopen(name, "rb");
    if(f == NULL) B->error("Cannot open $", name);
    if(fseek(f, offset, SEEK_SET)) { fclose(f); B->error("Cannot read $", name); }
    for(done = 0; done < v.elements; done += chunk) {
        chunk = v.elements - done < 4096 / size ? v.elements - done : 4096 / size;
        if(fread(buf, size, chunk, f) != (size_t)chunk) { fclose(f); B->error("$ is too short", name); }
        for(i = 0; i < chunk; i++) {
            double d;
            float fl;
            k = done + i;
            if(size == 4) { memcpy(&fl, buf + i * 4, 4); d = fl; }
            else if(size == 8) memcpy(&d, buf + i * 8, 8);
            else d = buf[i];
            if(v.type == CMM2_T_NBR) ((double *)a)[k] = d;
            else ((int64_t *)a)[k] = (int64_t)llround(d);
        }
        B->check_abort();
    }
    fclose(f);
}

/* USER STAT */
static void c_stat(char *p) {
    end_of(p);
    need_model();
    tm_stat(mdl.b);
}

/* USER FREE */
static void c_free(char *p) {
    end_of(p);
    freemodel();
}

/* USER(TIME) */
static void f_time(char *p, cmm2_value *r) {
    end_of(p);
    r->type = CMM2_T_NBR;
    r->f = lastms;
}

typedef struct { const char *name; void (*fn)(char *p); } command_t;
typedef struct { const char *name; void (*fn)(char *p, cmm2_value *r); } function_t;
static const command_t commands[] = {
    {"MODEL", c_model}, {"INFO", c_info}, {"RUN", c_run}, {"READ", c_read}, {"STAT", c_stat}, {"FREE", c_free},
};
static const function_t functions[] = {
    {"TIME", f_time},
};

static void command(char *line) {
    char *p;
    for(unsigned i = 0; i < sizeof(commands) / sizeof(commands[0]); i++)
        if((p = B->checkstring(line, commands[i].name)) != NULL) { commands[i].fn(p); return; }
    B->error("Unknown USER command: MODEL, INFO, RUN, READ, STAT or FREE");
}

static void function(char *args, cmm2_value *r) {
    char *p;
    for(unsigned i = 0; i < sizeof(functions) / sizeof(functions[0]); i++)
        if((p = B->checkstring(args, functions[i].name)) != NULL) { functions[i].fn(p, r); return; }
    B->error("Unknown USER function: TIME");
}

/* before the module goes: the model's memory is the module's heap, which goes with it, but let it go tidily */
static void forget(void) { freemodel(); }

static const cmm2user_head table = {
    {CMM2MOD_MAGIC, CMM2USER_VERSION, forget},
    CMM2USER_MAGIC,
    command,
    function,
};

const void *module_main(void) {
    B = cmm2_start->basic;
    if(B == NULL || B->version < CMM2USER_VERSION || B->size < sizeof(struct cmm2_basic))
        return NULL;
    return &table;
}
