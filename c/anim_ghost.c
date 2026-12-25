/* The bird that is a ghost, $BA9B3D-$BAA221: it is chased up the masts. The bird (type $22C), its second half (type $230), what falls from above and comes from the left
 * (type $1C4); it throws the eggs or the like of the scripts $FF1E32 and $FF1E0C. docs/anim.md
 *
 * It has three lives and flies along a path like the wasp (anim_wasp.c). Bits of OBJ_STATE of the bird: */
#include "anim.h"
#include "anim_boss.h"

enum { G_THROWS = 0x0001, G_CAME_FROM_ABOVE = 0x0004, G_HURT = 0x0200, G_WAS_HIT = 0x1000 };
#define HurtPause       OBJ_X_FRACTION          /* of the bird: frames until it can push a Kong again */

/* the first one of what it throws becomes a barrel for the Kong when its flight is over (state 5) */
#define ThrowsLeft      W16(0x06F3)
#define ThrowEvery      W16(0x06F5)             /* frames */
#define ThrowList       W16(0x06F7)             /* list in bank $BA: number of the thing, frames until the next one */
#define ThrowBarrel     W16(0x06F9)             /* so many are thrown before the one that becomes a barrel */
#define BarrelThing     W16(0x06FB)             /* object, 0 = none */
#define BarrelPlaces    W16(0x06FD)             /* list in bank $B6: x, y */
#define FromAboveTime   W16(0x0701)             /* frames until the next thing falls from above */
#define FromLeftTime    W16(0x0703)             /* ... comes from the left */
#define MadeBarrel      W16(0x0707)
#define ThrowTime       W16(0x0658)
/* when it is beaten */
#define ColorList       W16(0x0658)             /* ... and then the next feather of FEATHERS */
#define ColorTime       W16(0x065A)
#define EndStep         W16(0x065C)

static u16 table(u16 at) { return rom16(0xBA0000 | at); }

/* ---- a hit ---- */
/* $BA9C64: the bird or its second half has been hit */
static void bird_is_hit(void)
{
    u16 caller = CurObject, self = CurObject = boss(), half = other_object(BossPart);
    OBJ_STATE(self) = (OBJ_STATE(self) | G_WAS_HIT | G_HURT) & ~0x000A;
    if (!--BossLives) {
        OBJ_STATE(self) = 0;
        begin_animation(0x0201);
        NewObject = half;
        begin_new_animation(0x01FC);
        ColorList = 0xA0B8;
        ColorTime = 10;
        EndStep = 0;
    } else {
        OBJ_46(self) = BossLives == 2 ? 0xB1ED : 0xB413;                    /* the path of the next round */
        OBJ_CONTACT(self) = 0;
        begin_animation(0x0207);
        CurObject = half;
        OBJ_CONTACT(half) = 0;
        begin_animation(0x0208);
        CurObject = self;
        boss_is_thrown_back(self, 0xCEBE);
    }
    CurObject = caller;
}
NATIVE(0xBA9C64, ghost_bird_is_hit, RTS, X | Y) { ASSUME(BossPart); bird_is_hit(); cpu.x = CurObject; }

/* ---- what it throws ---------------------------------------------------------------------------------------------------------------------------- */
/* $BA9E84 */
static u16 put_at(u32 place)
{
    u16 made = other_object(NewObject);
    OBJ_X(made) = mem16(place);
    OBJ_Y(made) = mem16(place + 2);
    return made;
}
NATIVE(0xBA9E84, ghost_put_at, RTS, X) { cpu.x = put_at((u32)cpu.db << 16 | cpu.y); }

/* the thing has landed and bursts: a barrel lies at one of the places, by chance */
static void make_barrel(void)
{
    play_sound(0x0439);
    play_sound(0x053B);
    play_sound(0x063C);
    play_sound(0x073A);
    bool made_it = spawn_script(0x1E74);
    u16 number = Scratch650 = random_number(!made_it);
    reg16(0x4204, number);                      /* the console's own division */
    if (number > 3) {
        reg8(0x4206, 3);
        number = regr8(0x4216);
        number |= regr8(0x4217) << 8;
    }
    u16 barrel = put_at(0xB60000 | (u16)(4 * number + BarrelPlaces));
    OBJ_MESSAGE(barrel) = 0;
    MadeBarrel = barrel;
    set_bits(barrel + 0x12, ATTR_PRIORITY, 0x3000);
    CurObject = barrel;
    spawn_script(0x1E58);
    CurObject = Boss;
    BarrelThing = 0;
}

static void throw_one(void)
{
    enum { THINGS = 0xA134 };                   /* addresses of six records of 22 bytes */
    ASSUME(ThrowList >= 0xA0EC && ThrowList < THINGS);
    u16 number = table(ThrowList);
    ThrowEvery = table(ThrowList + 2);
    ThrowList += 4;
    ASSUME(number < 6);
    u16 thing = table(THINGS + 2 * number);
    spawn_script(negative(table(thing + 16)) ? 0x1E0C : 0x1E32);            /* the one that flies to the left, or to the right */
    u16 made = other_object(NewObject);
    OBJ_X(made) = table(thing);
    OBJ_Y(made) = table(thing + 2);
    OBJ_46(made) = table(thing + 4);
    OBJ_XTARGET(made) = table(thing + 6);
    OBJ_0C(made) = table(thing + 8);
    OBJ_GROUND_BELOW(made) = table(thing + 10);
    OBJ_22(made) = table(thing + 12);
    OBJ_28(made) = table(thing + 14);
    OBJ_XSPEED(made) = table(thing + 16);
    OBJ_4E(made) = table(thing + 18);
    OBJ_50(made) = table(thing + 20);
    OBJ_STATE(made) = 1;
    if (!ThrowBarrel) {
        set_bits(made + 0x12, ATTR_PRIORITY, 0x3000);
        BarrelThing = made;
        CurObject = Boss;
    } else {
        set_bits(made + 0x12, ATTR_PRIORITY, 0x1000);
        set_palette_number(made, 0x61);
    }
    play_sound(0x0532);
    ThrowBarrel--;
    if (--ThrowsLeft) ThrowTime = ThrowEvery;
    else OBJ_STATE(this_object()) &= ~G_THROWS;
}

/* $BA9D02 */
static void throws(void)
{
    if (BarrelThing && OBJ_STATE(other_object(BarrelThing)) == 5) make_barrel();
    if (!(OBJ_STATE(this_object()) & G_THROWS)) return;
    if (ThrowTime) ThrowTime--; else throw_one();
}
NATIVE(0xBA9D02, ghost_throws, RTS, 0) { ASSUME(cpu.db == 0xBA && is_object(Boss)); throws(); }

/* ---- what gets in the Kongs' way as they climb ---------------------------------------------------------------------------------------------------- */
/* $BA9F8C */
static u16 make_feather(void) { play_sound(0x0565); spawn(0xA4); return other_object(NewObject); }
NATIVE(0xBA9F8C, ghost_make_feather, RTS, X | Y) { cpu.x = make_feather(); cpu.y = active_kong(); }

enum { EVERY = 100, FIRST_ABOVE = 80, FIRST_LEFT = 20, FAST = 0x0200, FASTER = 0x0280 };
/* $BA9EEE: right above the Kong */
static u16 comes_from_above(void)
{
    u16 made = make_feather();
    OBJ_X(made) = OBJ_X(active_kong());
    OBJ_Y(made) = CameraY - 0x20;
    OBJ_YSPEED(made) = FAST;
    OBJ_YTARGET(made) = FASTER;
    OBJ_XSPEED(made) = OBJ_XTARGET(made) = 0;
    OBJ_42(made) = 0;
    OBJ_44(made) = 2;
    FromAboveTime = EVERY - 1;
    return made;
}
NATIVE(0xBA9EEE, ghost_from_above, RTS, X) { cpu.x = comes_from_above(); }
static void wait_or_come_from_above(void) { if (FromAboveTime) FromAboveTime--; else comes_from_above(); }

static void comes_from_left(void)
{
    u16 made = make_feather();
    OBJ_Y(made) = OBJ_Y(active_kong());
    OBJ_X(made) = CameraX - 0x20;
    OBJ_XSPEED(made) = FAST;
    OBJ_XTARGET(made) = FASTER;
    OBJ_YSPEED(made) = OBJ_YTARGET(made) = 0;
    OBJ_42(made) = 2;
    OBJ_44(made) = 0;
    FromLeftTime = EVERY - 1;
}

/* $BA9E91: by the height of the Kong. The level is climbed from the bottom, y = $0B80, to the top */
static void things_by_height(void)
{
    u16 y = OBJ_Y(active_kong());
    if (y >= 0x0B80) return;
    if (y >= 0x0AE2) FromAboveTime = FIRST_ABOVE;
    else if (y >= 0x0AAB) {                     /* a first one, always at the same place */
        if (OBJ_STATE(this_object()) & G_CAME_FROM_ABOVE) return;
        OBJ_X(comes_from_above()) = 0x020A;
        OBJ_STATE(CurObject) |= G_CAME_FROM_ABOVE;
    } else if (y >= 0x08B0) wait_or_come_from_above();
    else if (y >= 0x0608 || y < 0x0378) { FromAboveTime = FIRST_ABOVE; FromLeftTime = FIRST_LEFT; }     /* the places of the fights */
    else {
        wait_or_come_from_above();
        if (FromLeftTime) FromLeftTime--; else comes_from_left();
    }
}
NATIVE(0xBA9E91, ghost_things_by_height, RTS, 0) { things_by_height(); }

/* type $1C4: such a thing */
void ghost_feather(void)
{
    u16 self = this_object();
    ASSUME(OBJ_STATE(active_kong()) < 0x0100);  /* the table is read by it */
    if (!(rom16(0xB896B7 + (u16)(OBJ_STATE(active_kong()) * 4)) & 0x0040)) { load_hit_box(); boss_touches(0x0C18); }
    /* One that got a message would play a sound and be gone, but for a mistake: the original calls $F266, a routine of bank $B6, in its own bank, where there are only zeros
     * ("brk"). Nothing in the game has been seen to send it one. */
    ASSUME(!OBJ_MESSAGE(self));
    turn_xspeed(OBJ_42(self));
    turn_yspeed(OBJ_44(self));
    move_by_speed();
    remove_if_away();
    animate();
}
NATIVE(0xBA9C0E, ghost_feather, OBJ, 0) { ghost_feather(); }

/* ---- the end ------------------------------------------------------------------------------------------------------------------------------------ */
static void win(void) { call(0xBB8158); ask_kong_action(EVENT_WON); }
static void end(u16 self)
{
    enum { FEATHERS = 0xBAC8AB, FEATHER_SIZE = 12, LIST_ENDS = 1 };
    static const u16 flames[] = {0x0138, 0x019C, 0x019E, 0x01A0, 0x013C};
    u16 half = other_object(BossPart);
    ASSUME(EndStep < 3);
    switch (EndStep) {
    case 0: {                                   /* its colours go pale */
        if (--ColorTime) return;
        ColorTime = 10;
        ASSUME(ColorList >= 0xA0B8 && ColorList < 0xA0E0 && !(ColorList & 3));
        u16 list = ColorList;
        if (table(list + 2)) {
            set_palette_number(self, table(list + 2));
            set_palette_number(half, table(list));
            ColorList = list + 4;
            return;
        }
        EndStep++;
        play_sound(0x057C);
        for (int i = 0; i < 5; i++) spawn(flames[i]);
        OBJ_VISIBLE(Boss) = OBJ_VISIBLE(half) = HIDDEN;
        OBJ_ANIM_SPEED(Boss) = OBJ_ANIM_SPEED(half) = 0;
        ColorList = 0;
    }   /* fall through */
    case 1: {                                   /* one feather in each frame */
        spawn_shared(0x013A);
        u16 made = other_object(NewObject);
        OBJ_X(made) = OBJ_X(boss());
        OBJ_Y(made) = OBJ_Y(Boss);
        ASSUME(ColorList < 15 * FEATHER_SIZE);
        u32 feather = FEATHERS + ColorList;
        OBJ_XSPEED(made) = rom16(feather);
        OBJ_XTARGET(made) = rom16(feather + 2);
        OBJ_YSPEED(made) = rom16(feather + 4);
        OBJ_YTARGET(made) = rom16(feather + 6);
        OBJ_42(made) = rom8(feather + 8);
        OBJ_44(made) = rom8(feather + 9);
        OBJ_ANIM_SPEED(made) = rom16(feather + 10);
        if (rom16(feather + FEATHER_SIZE) != LIST_ENDS) { ColorList += FEATHER_SIZE; return; }
        ColorTime = 120;
        EndStep++;
    }   /* fall through */
    case 2:                                     /* two seconds, and then as soon as the Kong stands on something */
        if (ColorTime && --ColorTime) return;
        if (!(OBJ_CONTACT(active_kong()) & TOUCH_GROUND)) return;
        ColorTime--;
        win();
    }
}

/* ---- the bird: type $22C ------------------------------------------------------------------------------------------------------------------------ */
static void set_up(u16 self)
{
    call(0xB4AEAF);
    HurtPause(self) = 0;
    OBJ_MESSAGE(self) = 0;
    TextFlags = WayFlags = TalkFlags = 0;
    MadeBarrel = FromAboveTime = FromLeftTime = BarrelThing = 0;
    OBJ_STATE(self) = 0x10;
    W16(0x065A) = 0xAFE7;
    BossLives = 3;
    spawn(0x9E);
    Boss = self;
    BossPart = OBJ_42(self) = NewObject;
    OBJ_44(self) = 0;
    boss_next_steps();
}
/* pushes the Kong away, not more often than three times a second */
static void push_if_touched(void)
{
    load_hit_box();
    if (!boss_touches(0x7B)) return;
    cpu.a = EVENT_STOMP;
    cpu.y = 0xFE00;
    call(0xB3A600);
    HurtPause(boss()) = 20;
}

void ghost_bird(void)
{
    u16 self = this_object();
    if (!OBJ_42(self)) set_up(self);
    if (!BossLives) { end(self); animate(); return; }
    if (OBJ_MESSAGE(self)) { OBJ_MESSAGE(self) = 0; bird_is_hit(); }
    if (OBJ_STATE(self) & G_HURT) {
        if (HurtPause(self)) HurtPause(self)--;
        else push_if_touched();
    } else { load_hit_box(); boss_touches(0); }
    cpu.a = OBJ_44(self);
    cpu.x = self;
    call(0xB6B68F);
    if (!OBJ_44(CurObject)) boss_next_steps();
    throws();
    things_by_height();
    animate();
}
NATIVE(0xBA9B3D, ghost_bird, OBJ, 0) { u8 db = cpu.db; cpu.db = 0xBA; ghost_bird(); cpu.db = db; }

/* type $230: its second half */
void ghost_bird_body(void)
{
    u16 self = this_object();
    if (BossLives) {
        if (OBJ_MESSAGE(self)) { OBJ_MESSAGE(self) = 0; bird_is_hit(); }
        if (!(OBJ_STATE(boss()) & G_HURT)) { load_hit_box(); boss_touches(0); }
        else if (!HurtPause(Boss)) push_if_touched();
    }
    animate();
}
NATIVE(0xBAA1C6, ghost_bird_body, OBJ, 0) { ghost_bird_body(); }
