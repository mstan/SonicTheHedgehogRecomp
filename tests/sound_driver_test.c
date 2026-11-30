/* Command, state and launcher contract checks; audio execution is qualified
 * separately in the built game. All file writes use the caller's scratch. */
#include "sonic1_sound_driver.h"
#include "sonic1_debug.h"
#include "sonic1_clone_metadata.h"
#include "sonic1_sound_assets.h"
#include "genesis_runtime.h"
#include "mod_transaction.h"
#include "recomp_launcher.h"
#include <stdio.h>
#include <string.h>
#define CHECK(x) do { if(!(x)) { fprintf(stderr,"line %d: %s\n",__LINE__,#x);return 1; } } while(0)
M68KState g_cpu;
uint8_t g_ram[65536],g_rom[0x400000];
static uint32_t called,argument,tail,pcm_checks,vblanks,stop_base;
void recomp_call_addr(uint32_t pc) {
    called=pc;argument=g_cpu.D[0];
    if(pc==0x29A8u) { vblanks++;g_cpu.D[0]=0xDEADBEEF; }
    if(pc==S1_CLONE_PCM_IDLE)g_cpu.D[0]=++pcm_checks>=3;
    if(pc==S1_CLONE_STOP_ALL) { stop_base=g_cpu.A[6];g_cpu.A[6]=0; }
}
void recomp_tail_call(uint32_t pc) { tail=pc; }
void m68k_write8(uint32_t pc,uint8_t value) { g_ram[pc&65535]=value; }
void m68k_write16(uint32_t pc,uint16_t value) { m68k_write8(pc,value>>8);m68k_write8(pc+1,value); }
static int common_context;
static int common_count(void *ctx) { return ctx==&common_context?1:0; }
static int common_package(void *ctx,int n,RecompLauncherCModPackage *out)
{ if(ctx!=&common_context||n)return 0;memset(out,0,sizeof *out);strcpy(out->id,"common");return 1; }
int main(int argc,char **argv)
{
    CHECK(argc==3 || argc==4); /* verified ROM and <new scratch>/settings.ini */
    CHECK(genesis_mod_initialize("sonic1.sound-contract",g_rom,sizeof g_rom));
    s1_sound_load_settings(argv[2]);CHECK(!s1_sound_selected());CHECK(!s1_sound_active());
    g_ram[0xF003]=0x5A;CHECK(!s1_sound_hook(0x1396));CHECK(g_ram[0xF003]==0x5A);
    uint8_t original[S1_SOUND_STATE_BYTES],clone[S1_SOUND_STATE_BYTES];
    s1_sound_state_save(original);CHECK(s1_sound_state_valid(original));
    if(!s1_sound_available()) {
        CHECK(!s1_sound_select(1));
        CHECK(!s1_sound_selected() && !s1_sound_active());
        CHECK(s1_sound_state_valid(original));CHECK(!s1_sound_hook(0x71B4C));
        puts("PASS: build without replacement payload stays original and refuses activation");return 0;
    }
    CHECK(s1_sound_uses_rom());
    FILE *rom=fopen(argv[1],"rb");CHECK(rom);CHECK(fread(g_rom,1,0x80000,rom)==0x80000);fclose(rom);
    CHECK(s1_sound_select(1));CHECK(s1_sound_verified());CHECK(s1_sound_select(0));
    RecompLauncherCModProvider base={0};base.ctx=&common_context;
    base.package_count=base.feature_count=common_count;base.package_get=common_package;
    const RecompLauncherCModProvider *mods=s1_sound_mods(&base);
    CHECK(mods->package_count(mods->ctx)==4 && mods->feature_count(mods->ctx)==5);
    RecompLauncherCModPackage package;
    CHECK(mods->package_get(mods->ctx,3,&package)&&!strcmp(package.id,"common"));
    CHECK(mods->package_get(mods->ctx,2,&package)&&!package.enabled&&!strcmp(package.id,"sonic1.easy-access"));
    CHECK(mods->package_get(mods->ctx,1,&package)&&!package.enabled&&!strcmp(package.id,"sonic1.bug-fixes"));
    CHECK(mods->package_get(mods->ctx,0,&package)&&!package.enabled);
    CHECK(mods->feature_enable(mods->ctx,"sonic1.audio.clone-driver","sound-driver",1));
    CHECK(mods->commit(mods->ctx,"unused"));
    s1_sound_load_settings(argv[2]);CHECK(s1_sound_selected());
    uint8_t before_boot[S1_SOUND_STATE_BYTES];s1_sound_state_save(before_boot);
    s1_sound_post_reset();CHECK(s1_sound_active());CHECK(!memcmp(g_rom+0x80000,"S1CR",4));
    g_ram[0xFE08]=1;CHECK(!s1_debug_hook(0x166C8));CHECK(!s1_debug_active());
    CHECK(!mods->feature_resource_count(mods->ctx,"sonic1.audio.clone-driver","sound-driver"));
    CHECK(s1_sound_state_valid(before_boot));
    if(argc==4) {
        s1_sound_dispatch_miss(!strcmp(argv[3],"missingdata")?S1_SOUND_MUSIC_BASE:S1_CLONE_LOAD_ADDRESS+1);return 2;
    }
    CHECK(!s1_sound_netplay_allowed());s1_sound_state_save(clone);
    CHECK(s1_sound_state_valid(clone)&&!s1_sound_state_valid(original));
    for(unsigned queue=0;queue<3;queue++)for(unsigned id=0;id<256;id++) {
        uint32_t pc=0x1396+6*queue;
        unsigned mapped=((id>=0x81&&id<=0x93)||(id>=0xA0&&id<=0xD0))?id-0x80:
            id>=0xE0&&id<=0xE4?id+0x1B:0;
        g_cpu.D[0]=0x12340000|id;g_cpu.SR=0x271F;called=argument=0;
        CHECK(s1_sound_hook(pc));
        CHECK(g_cpu.D[0]==(0x12340000|id));
        CHECK((g_cpu.SR&31)==(SR_X|(id&128?SR_N:0)|(!id?SR_Z:0)));
        CHECK(!mapped || (argument==mapped && called==(queue==0?S1_CLONE_QUEUE_MUSIC:queue==1?S1_CLONE_QUEUE_SFX:S1_CLONE_QUEUE_EXTRA)));
        CHECK(mapped || !called);CHECK(g_ram[0xF003]==0x5A);
    }
    CHECK(s1_sound_hook(0x13C4));CHECK(tail==0x13CA);
    CHECK(g_ram[0xF000+S1_CLONE_PAUSE_OFFSET]==1&&g_ram[0xF003]==0x5A);
    CHECK(s1_sound_hook(0x1404));CHECK(tail==0x140A);
    CHECK(g_ram[0xF000+S1_CLONE_PAUSE_OFFSET]==128&&g_ram[0xF003]==0x5A);
    g_ram[0xF600]=4;g_cpu.A[6]=0x12345678;called=0;
    CHECK(s1_sound_hook(0x1404));CHECK(tail==0x140A&&called==S1_CLONE_STOP_ALL);
    CHECK(stop_base==0xFFF000&&g_cpu.A[6]==0x12345678);
    CHECK(!g_ram[0xF000+S1_CLONE_PAUSE_OFFSET]);
    g_cpu.D[0]=0x12340080;g_cpu.SR=0x271F;
    CHECK(!s1_sound_hook(0x3562));CHECK(g_cpu.D[0]==0x12340000&&g_cpu.SR==0x271F);
    g_cpu.D[0]=0x123400D0;
    CHECK(!s1_sound_hook(0x3562));CHECK(g_cpu.D[0]==0x12340050);
    M68KState saved=g_cpu;
    CHECK(!s1_sound_hook(0x2EF2));CHECK(pcm_checks==3&&vblanks==3);
    CHECK(g_ram[0xF62A]==0x14&&!memcmp(&g_cpu,&saved,sizeof saved));
    CHECK(s1_sound_hook(0x71B4C));CHECK(called==S1_CLONE_GUARDED_UPDATE);
    CHECK(s1_sound_select(0));CHECK(s1_sound_active()&&s1_sound_state_valid(clone));
    s1_sound_post_reset();CHECK(s1_sound_active()); /* rewind/re-entry cannot apply a pending UI edit */
    CHECK(s1_sound_commit());s1_sound_load_settings(argv[2]);s1_sound_post_reset();
    CHECK(!s1_sound_active()&&!s1_sound_state_valid(clone)&&s1_sound_state_valid(original));
    CHECK(s1_sound_netplay_allowed());CHECK(!s1_sound_hook(0x71B4C));
    CHECK(mods->feature_enable(mods->ctx,"sonic1.bug-fixes","debug-transporters",1));
    CHECK(!s1_debug_active());CHECK(mods->commit(mods->ctx,"unused"));
    s1_sound_load_settings(argv[2]);s1_sound_post_reset();CHECK(s1_debug_active());
    CHECK(!s1_sound_state_valid(original));CHECK(s1_debug_hook(0x166C8));
    g_cpu.A[0]=0xFFD800;g_ram[0xD800]=0x72;g_ram[0xD824]=6;g_ram[0xF7C8]=0x81;
    CHECK(!s1_debug_hook(0x16668));CHECK(!g_ram[0xF7C8]&&!g_ram[0xD824]);
    CHECK(mods->feature_enable(mods->ctx,"sonic1.bug-fixes","debug-transporters",0));
    CHECK(s1_debug_active());CHECK(mods->commit(mods->ctx,"unused"));
    s1_sound_load_settings(argv[2]);s1_sound_post_reset();
    CHECK(!s1_debug_active() && !s1_access_selected() && !s1_access_active());
    CHECK(s1_sound_state_valid(original));
    RecompLauncherCModFeature access;
    CHECK(mods->feature_get(mods->ctx,2,&access)&&!access.enabled&&!strcmp(access.id,"level-select"));
    CHECK(mods->feature_get(mods->ctx,3,&access)&&!access.enabled&&!strcmp(access.id,"debug-mode"));
    CHECK(!s1_access_select(3,1));
    CHECK(!mods->feature_enable(mods->ctx,"sonic1.easy-access","unknown",1));
    CHECK(mods->feature_enable(mods->ctx,"sonic1.easy-access","level-select",1));
    CHECK(!s1_access_active() && s1_sound_state_valid(original));
    CHECK(mods->commit(mods->ctx,"unused"));
    s1_sound_load_settings(argv[2]);CHECK(s1_access_selected()==S1_ACCESS_LEVEL_SELECT);
    uint8_t level_select[S1_SOUND_STATE_BYTES];s1_sound_state_save(level_select);
    CHECK(!s1_sound_state_valid(original));
    s1_sound_post_reset();CHECK(s1_sound_state_valid(level_select));
    saved=g_cpu;tail=0;
    CHECK(s1_debug_hook(0x3242)&&tail==0x3254&&g_ram[0xFFE0]==1);
    CHECK(!memcmp(&g_cpu,&saved,sizeof saved));
    g_ram[0xFFE2]=g_ram[0xFFFA]=0;
    CHECK(!s1_debug_hook(0x3982)&&!g_ram[0xFFE2]&&!g_ram[0xFFFA]);
    CHECK(mods->feature_enable(mods->ctx,"sonic1.easy-access","level-select",0));
    CHECK(mods->feature_enable(mods->ctx,"sonic1.easy-access","debug-mode",1));
    s1_sound_post_reset();CHECK(s1_access_active()==S1_ACCESS_LEVEL_SELECT);
    CHECK(s1_sound_state_valid(level_select)); /* pending changes cannot alter replay/rewind */
    CHECK(mods->commit(mods->ctx,"unused"));
    s1_sound_load_settings(argv[2]);s1_sound_post_reset();
    CHECK(s1_access_active()==S1_ACCESS_DEBUG && !s1_sound_state_valid(level_select));
    tail=0;CHECK(!s1_debug_hook(0x3242)&&!tail);
    for(unsigned gate=0;gate<2;gate++) {
        uint32_t pc=gate?0x4704:0x3982;
        g_ram[0xFFF0]=0;g_ram[0xFFF1]=1;
        g_ram[0xFFE2]=g_ram[0xFFFA]=0;
        CHECK(!s1_debug_hook(pc)&&!g_ram[0xFFE2]&&!g_ram[0xFFFA]);
        g_ram[0xFFF0]=0x80;g_ram[0xFFF1]=0;
        CHECK(!s1_debug_hook(pc)&&!g_ram[0xFFE2]&&!g_ram[0xFFFA]);
        g_ram[0xFFF0]=0;
        CHECK(!s1_debug_hook(pc)&&g_ram[0xFFE2]==1&&g_ram[0xFFFA]==1);
        CHECK(!memcmp(&g_cpu,&saved,sizeof saved));
    }
    char image[1024];s1_sound_config_image(image,sizeof image);
    CHECK(strstr(image,"sonic1.easy_level_select=0\n")&&strstr(image,"sonic1.easy_debug=1\n"));
    CHECK(mods->set_enabled(mods->ctx,"sonic1.easy-access",0));
    CHECK(mods->commit(mods->ctx,"unused"));
    s1_sound_load_settings(argv[2]);s1_sound_post_reset();
    CHECK(!s1_access_active()&&!s1_debug_active()&&!s1_sound_selected());
    CHECK(s1_sound_state_valid(original));
    puts("PASS: all 256 IDs in three queues, pause isolation, boot selection, snapshot identity, mod composition and settings persistence");
    return 0;
}
