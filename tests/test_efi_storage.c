#include "northstar/efi_storage.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { const char *path; uint8_t data[NS_MARKER_SIZE]; size_t size; int exists; } file_t;
typedef struct { file_t files[2]; int fail_write; int fail_flush; int fail_readback; int flushed; } fake_t;
typedef struct { file_t *file; size_t pos; int writing; } handle_t;

static file_t *find(fake_t *f, const char *path) {
    size_t i;
    for (i=0;i<2;i++) if (f->files[i].path && strcmp(f->files[i].path,path)==0) return &f->files[i];
    return 0;
}
static uintptr_t op_read(void *ctx,const char *p,void **out) {
    fake_t*f=ctx; file_t*x=find(f,p); handle_t*h;
    if(!x||!x->exists)return 1;
    h=calloc(1,sizeof(*h)); if(!h)return 1; h->file=x; *out=h; return 0;
}
static uintptr_t op_write(void *ctx,const char *p,void **out) {
    fake_t*f=ctx; file_t*x=find(f,p); handle_t*h;
    if(!x)return 1; h=calloc(1,sizeof(*h)); if(!h)return 1;
    x->exists=1; x->size=0; h->file=x; h->writing=1; *out=h; return 0;
}
static uintptr_t op_read_bytes(void *ctx,void *v,uint8_t*b,size_t cap,size_t*n) {
    fake_t*f=ctx; handle_t*h=v; size_t left;
    if(f->fail_readback && f->flushed && h->file->size==NS_MARKER_SIZE && h->pos==0) return 1;
    left=h->file->size-h->pos; *n=left<cap?left:cap;
    memcpy(b,h->file->data+h->pos,*n); h->pos+=*n; return 0;
}
static uintptr_t op_write_bytes(void *ctx,void *v,const uint8_t*b,size_t len,size_t*n) {
    fake_t*f=ctx; handle_t*h=v;
    if(f->fail_write)return 1;
    *n=len>5?5:len; memcpy(h->file->data+h->pos,b,*n); h->pos+=*n;
    if(h->pos>h->file->size)h->file->size=h->pos; return 0;
}
static uintptr_t op_flush(void *ctx,void *v) { fake_t*f=ctx; (void)v; f->flushed=1; return f->fail_flush; }
static uintptr_t op_close(void *ctx,void *v) { (void)ctx; free(v); return 0; }

int main(void) {
    fake_t f={0}; ns_storage_ops ops={op_read,op_write,op_read_bytes,op_write_bytes,op_flush,op_close};
    ns_marker a={10,NS_STABLE,NS_SLOT_A,NS_SLOT_A,0,3,0};
    ns_marker next={11,NS_PENDING,NS_SLOT_A,NS_SLOT_B,0,3,0}, got;
    uint8_t raw[NS_MARKER_SIZE];
    f.files[0].path="a"; f.files[1].path="b";
    ns_marker_encode(&a,raw); memcpy(f.files[0].data,raw,sizeof raw); f.files[0].size=sizeof raw; f.files[0].exists=1;
    assert(ns_marker_store_update(&ops,&f,"a","b",&next)==NS_OK);
    assert(f.files[0].size==NS_MARKER_SIZE);
    assert(ns_marker_decode(f.files[1].data,f.files[1].size,&got)==NS_OK && got.seq==11);

    next.seq=12; f.fail_write=1;
    assert(ns_marker_store_update(&ops,&f,"a","b",&next)==NS_ERR_IO);
    f.fail_write=0; f.fail_flush=1;
    assert(ns_marker_store_update(&ops,&f,"a","b",&next)==NS_ERR_IO);
    f.fail_flush=0; f.fail_readback=1;
    assert(ns_marker_store_update(&ops,&f,"a","b",&next)!=NS_OK);
    puts("test_efi_storage: all assertions passed"); return 0;
}
