#include "northstar/boot_state.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static void wr(const char *p, const uint8_t *b, size_t n){FILE*f=fopen(p,"wb");fwrite(b,1,n,f);fclose(f);}
int main(void){
    ns_marker m={5,NS_PENDING,NS_SLOT_A,NS_SLOT_B,1,3,0}, o; uint8_t b[NS_MARKER_SIZE];
    ns_marker_encode(&m,b);
    assert(ns_marker_decode(b,NS_MARKER_SIZE,&o)==NS_OK && o.seq==5 && o.state==NS_PENDING);
    assert(ns_marker_decode(b,NS_MARKER_SIZE-1,&o)==NS_ERR_SIZE);          /* torn/short */
    b[9]^=1; assert(ns_marker_decode(b,NS_MARKER_SIZE,&o)==NS_ERR_CRC); b[9]^=1; /* bit flip */
    b[0]^=1; assert(ns_marker_decode(b,NS_MARKER_SIZE,&o)==NS_ERR_MAGIC); b[0]^=1;
    assert(ns_transition_ok(NS_STABLE,NS_STAGING)==NS_OK);
    assert(ns_transition_ok(NS_STABLE,NS_COMMITTING)==NS_ERR_TRANSITION);  /* no skip to commit */
    assert(ns_transition_ok(NS_PENDING,NS_STABLE)==NS_ERR_TRANSITION);     /* must roll back first */
    /* load_best: higher seq wins; corrupt copy ignored; both bad -> NONE */
    ns_marker n=m; n.seq=6; uint8_t b2[NS_MARKER_SIZE]; ns_marker_encode(&n,b2);
    wr("/tmp/ma",b,NS_MARKER_SIZE); wr("/tmp/mb",b2,NS_MARKER_SIZE);
    assert(ns_marker_load_best("/tmp/ma","/tmp/mb",&o)==NS_OK && o.seq==6);
    b2[3]^=0xFF; wr("/tmp/mb",b2,NS_MARKER_SIZE);
    assert(ns_marker_load_best("/tmp/ma","/tmp/mb",&o)==NS_OK && o.seq==5);
    wr("/tmp/ma",b,5);
    assert(ns_marker_load_best("/tmp/ma","/tmp/mb",&o)==NS_ERR_NONE);
    assert(ns_marker_load_best("/nonexistent1","/nonexistent2",&o)==NS_ERR_NONE);
    /* path/output validation: null, empty and aliased paths must not reach stdio */
    assert(ns_marker_load_best(NULL, "/tmp/mb", &o) == NS_ERR_RANGE);
    assert(ns_marker_load_best("/tmp/ma", NULL, &o) == NS_ERR_RANGE);
    assert(ns_marker_load_best("/tmp/ma", "/tmp/mb", NULL) == NS_ERR_RANGE);
    assert(ns_marker_load_best("", "/tmp/mb", &o) == NS_ERR_RANGE);
    assert(ns_marker_load_best("/tmp/ma", "/tmp/ma", &o) == NS_ERR_RANGE);
    puts("test_boot_state: all assertions passed"); return 0;}
