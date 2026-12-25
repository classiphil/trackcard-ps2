/* All texts, German and English, and the text for the card display */
#include <stdio.h>
#include <string.h>
#include "ui.h"

ui_t UI;

static const char *const words[][2] = {
    [W_REPEAT_OFF] = {"Wiederholen aus", "Repeat off"},
    [W_REPEAT_ALL] = {"Alle wiederholen", "Repeat all"},
    [W_REPEAT_ONE] = {"Titel wiederholen", "Repeat track"},
    [W_READ_CONTINUOUS] = {"Lesemodus: durchgehend", "Read mode: continuous"},
    [W_READ_BLOCKS] = {"Lesemodus: Bl\xC3\xB6""cke", "Read mode: blocks"},
    [W_ANALOG_ON] = {"Ton: Optik + Analog", "Audio: optical + analog"},
    [W_ANALOG_OFF] = {"Ton: nur Optik", "Audio: optical only"},
    [W_CARD_UPRIGHT] = {"Karte: hochkant", "Card: upright"},
    [W_CARD_ACROSS] = {"Karte: quer", "Card: across"},
    [W_CARD_FOUND] = {"Karte verbunden", "Card connected"},
    [W_NOT_SAVED] = {"Karte: nicht gespeichert", "Card: not saved"},
};

const char *ui_word(int i) { return words[i][UI.language]; }

void ui_next_time(void)
{
    UI.time_mode = (UI.time_mode + 1) % 3;
    UI.time_until = UI.ms + 1500;
}

int ui_time_seconds(int kind)
{
    int s = kind == 2 ? P.t[P.count - 1].end - P.pos : kind == 1 ? P.t[P.cur].end - P.pos : P.pos - P.t[P.cur].start;
    return s < 0 ? 0 : s / 75;
}

void ui_card_text(char *z, int room)
{
    static const char *const repeat[][2] = {{"WDH AUS", "RPT OFF"}, {"WDH ALLE", "RPT ALL"}, {"WDH EINS", "RPT ONE"}};
    static const char *const message[][2] = {{"KEINE CD", "NO DISC"}, {"LESE CD", "READING"}, {"DATEN-CD", "DATA CD"}};
    static const char *const time_names[][2] = {{"TITELZEIT", "TRACK TIME"}, {"REST TITEL", "TRACK LEFT"}, {"REST CD", "CD LEFT"}};
    static const char *const prefixes[] = {"", "-", "CD -"};
    const char *prefix = "";
    char top[24];
    int s, l = UI.language;
    (void)room;
    if (P.state == ST_ASK) { /* X and O are the buttons */
        sprintf(z, l == S_DE ? "WEITER %02d?\nX JA  O NEIN" : "RESUME %02d?\nX YES  O NO", P.t[P.cur].number % 100);
        return;
    }
    if (P.state < ST_STOPPED) {
        sprintf(z, "%s\n--:--", message[P.state == ST_EMPTY ? 0 : P.state == ST_LOADING ? 1 : 2][l]);
        return;
    }
    if (P.state == ST_STOPPED && P.cur == 0 && P.pos == P.t[0].start) {
        s = (P.t[P.count - 1].end - P.t[0].start) / 75;
        sprintf(top, l == S_DE ? "%d TITEL" : P.count == 1 ? "%d TRACK" : "%d TRACKS", P.count);
    } else {
        s = ui_time_seconds(UI.time_mode);
        prefix = prefixes[UI.time_mode];
        sprintf(top, "%s %02d", P.state == ST_PAUSED ? "PAUSE" : l == S_DE ? "TITEL" : "TRACK", P.t[P.cur].number);
    }
    sprintf(z, "%s\n%s%02d:%02d", (int)(UI.time_until - UI.ms) > 0 ? time_names[UI.time_mode][l] : P.show_repeat ? repeat[P.repeat][l] : top, prefix, s / 60, s % 60);
}

void ui_card_lines(card_lines_t *c)
{
    static const char *const message[][2][2] = {{{"KEINE", "CD"}, {"NO", "DISC"}}, {{"LESE", "CD"}, {"READING", ""}}, {{"DATEN-", "CD"}, {"DATA", "CD"}}};
    static const char *const time_names[][2] = {{"ZEIT", "TIME"}, {"REST", "LEFT"}, {"REST CD", "CD LEFT"}};
    static const char *const repeat[][2] = {{"WDH AUS", "RPT OFF"}, {"WDH ALLE", "RPT ALL"}, {"WDH EINS", "RPT ONE"}};
    int l = UI.language, s;
    const char *track = l == S_DE ? "TITEL" : "TRACK";
    memset(c, 0, sizeof(*c));
    if (P.state == ST_ASK) {
        strcpy(c->top, l == S_DE ? "WEITER?" : "RESUME?");
        sprintf(c->number, "%02d", P.t[P.cur].number % 100);
        strcpy(c->below, l == S_DE ? "X JA" : "X YES");
        strcpy(c->time, l == S_DE ? "O NEIN" : "O NO");
        return;
    }
    if (P.state < ST_STOPPED) {
        const char *const *m = message[P.state == ST_EMPTY ? 0 : P.state == ST_LOADING ? 1 : 2][l];
        strcpy(c->top, m[0]);
        strcpy(c->below, m[1]);
        strcpy(c->time, "--:--");
        return;
    }
    if (P.state == ST_STOPPED && P.cur == 0 && P.pos == P.t[0].start) { /* the whole CD: "12 TRACKS" */
        s = (P.t[P.count - 1].end - P.t[0].start) / 75;
        strcpy(c->top, "CD");
        sprintf(c->number, "%d", P.count % 100);
        strcpy(c->below, l == S_DE ? "TITEL" : P.count == 1 ? "TRACK" : "TRACKS");
    } else {
        s = ui_time_seconds(UI.time_mode);
        strcpy(c->top, P.state == ST_PAUSED ? "PAUSE" : track);
        sprintf(c->number, "%02d", P.t[P.cur].number % 100);
        strcpy(c->below, time_names[UI.time_mode][l]);
    }
    if (P.show_repeat)
        strcpy(c->top, repeat[P.repeat][l]);
    sprintf(c->time, "%02d:%02d", s / 60 % 100, s % 60);
}
