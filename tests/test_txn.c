#include "northstar/txn.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
static ns_marker fresh(void){ ns_marker m={1,NS_STABLE,NS_SLOT_A,NS_SLOT_A,0,3,0}; return m; }
static void start(ns_marker *m){ assert(ns_txn_begin(m,NS_SLOT_B,3)==NS_OK); assert(ns_txn_activate(m)==NS_OK); }

int main(void){
    ns_marker m;
    /* happy path: two healthy boots then commit; candidate becomes active */
    m=fresh(); start(&m);
    assert(ns_boot_select(&m)==NS_SLOT_B); assert(ns_health_report(&m,1)==NS_OK && m.state==NS_PROBATION);
    assert(ns_boot_select(&m)==NS_SLOT_B); assert(ns_health_report(&m,1)==NS_OK && m.state==NS_COMMITTING);
    assert(ns_boot_select(&m)==NS_SLOT_B); assert(ns_finalize(&m)==NS_OK);
    assert(m.state==NS_STABLE && m.active==NS_SLOT_B && m.attempts==0);
    /* cannot begin staging onto the active slot, or while a txn is open */
    assert(ns_txn_begin(&m,NS_SLOT_B,3)==NS_ERR_RANGE);
    /* unhealthy first boot -> rollback to A, active unchanged */
    m=fresh(); start(&m);
    assert(ns_boot_select(&m)==NS_SLOT_B); assert(ns_health_report(&m,0)==NS_OK && m.state==NS_ROLLING_BACK);
    assert(ns_boot_select(&m)==NS_SLOT_A); assert(ns_finalize(&m)==NS_OK && m.active==NS_SLOT_A && m.state==NS_STABLE);
    /* second-boot failure also rolls back (never trust before second check) */
    m=fresh(); start(&m); ns_boot_select(&m); ns_health_report(&m,1);
    ns_boot_select(&m); ns_health_report(&m,0); assert(m.state==NS_ROLLING_BACK);
    /* dead kernel: no health report ever; attempts exhaust, loader falls back to A */
    m=fresh(); start(&m);
    for(int i=0;i<3;i++) assert(ns_boot_select(&m)==NS_SLOT_B);
    assert(ns_boot_select(&m)==NS_SLOT_A && m.state==NS_ROLLING_BACK);
    assert(ns_boot_select(&m)==NS_SLOT_A);            /* repeated reboot during rollback stays on A */
    assert(ns_finalize(&m)==NS_OK && m.state==NS_STABLE);
    /* public transaction APIs reject invalid pointers and enum/range inputs */
    assert(ns_txn_begin(NULL, NS_SLOT_B, 3) == NS_ERR_RANGE);
    assert(ns_txn_activate(NULL) == NS_ERR_RANGE);
    assert(ns_txn_abort_staging(NULL) == NS_ERR_RANGE);
    assert(ns_health_report(NULL, 1) == NS_ERR_RANGE);
    assert(ns_health_report(&m, 2) == NS_ERR_RANGE);
    assert(ns_finalize(NULL) == NS_ERR_RANGE);
    m=fresh(); assert(ns_txn_begin(&m, (ns_slot)2, 3) == NS_ERR_RANGE);\n    assert(ns_txn_begin(&m, (ns_slot)-1, 3) == NS_ERR_RANGE);
    /* illegal calls rejected */
    m=fresh(); assert(ns_health_report(&m,1)==NS_ERR_TRANSITION); assert(ns_txn_activate(&m)==NS_ERR_TRANSITION);
    assert(ns_txn_begin(&m,NS_SLOT_B,0)==NS_ERR_RANGE);
    /* staging abort */
    m=fresh(); assert(ns_txn_begin(&m,NS_SLOT_B,3)==NS_OK); assert(ns_txn_abort_staging(&m)==NS_OK && m.state==NS_STABLE);
    /* fuzz: random events never loop; always reaches STABLE in bounded steps; never boots candidate after ROLLING_BACK */
    srand(12345);
    for(int t=0;t<20000;t++){
        m=fresh(); m.max_attempts=1+rand()%8; start(&m); m.max_attempts=1+rand()%8; int rolled=0, steps=0;
        while(m.state!=NS_STABLE){
            assert(++steps<100);
            ns_slot s=ns_boot_select(&m);
            if(m.state==NS_ROLLING_BACK) rolled=1;
            if(rolled) assert(s==m.active);
            int r=rand()%4;                             /* 0 dead kernel, 1 fail, else pass */
            if(s==m.candidate && m.state!=NS_ROLLING_BACK && m.state!=NS_COMMITTING && r)
                ns_health_report(&m, r>1);
            if(m.state==NS_ROLLING_BACK) rolled=1;
            if(m.state==NS_COMMITTING||m.state==NS_ROLLING_BACK) ns_finalize(&m);
        }
        assert(m.candidate==m.active && m.attempts==0);
    }
    assert(ns_marker_save(NULL, "/tmp/mb", &m) == NS_ERR_RANGE);
    assert(ns_marker_save("/tmp/ma", NULL, &m) == NS_ERR_RANGE);
    assert(ns_marker_save("/tmp/ma", "/tmp/ma", &m) == NS_ERR_RANGE);
    /* persistence: alternate copies; torn newer copy falls back to previous */
    remove("/tmp/ta");remove("/tmp/tb");
    m=fresh(); assert(ns_marker_save("/tmp/ta","/tmp/tb",&m)==NS_OK && m.seq==1);
    start(&m); assert(ns_marker_save("/tmp/ta","/tmp/tb",&m)==NS_OK && m.seq==2);
    ns_marker o; assert(ns_marker_load_best("/tmp/ta","/tmp/tb",&o)==NS_OK && o.seq==2 && o.state==NS_PENDING);
    FILE*f=fopen("/tmp/tb","wb"); fwrite("junk",1,4,f); fclose(f);   /* tear the newer copy (seq2 landed in tb) */
    assert(ns_marker_load_best("/tmp/ta","/tmp/tb",&o)==NS_OK && o.seq==1 && o.state==NS_STABLE);
    puts("test_txn: all assertions passed"); return 0; }
