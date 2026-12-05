/* PS5 Cleanup - gemeinsamer C-Kern
 * Copyright (C) 2026 da_Chris86 - Lizenz: GPL-3.0-or-later (siehe LICENSE)
 *
 * kern_konsole.c - Modell und Laufwerks-Kopplung, 1:1 aus Kern.cs (1.0.5):
 * ModellTyp, ModellDigital, ModellReihe, LaufwerkText, KopplungsStufe,
 * KopplungsText (bis 1.0.10 auch SCHLUSS_TEXT, die Anleitung "Datenbank neu aufbauen" - seit 1.0.7 nie gezeigt). Nur Anzeige - die Kopplung wird nie angefasst.
 */
#include "kern.h"
#include <stdlib.h>

const char *kern_modell_typ(arena *a, const char *m)
{
    const char *x = a_gross(a, r_r(a, m ? m : "", "\\s", ""));
    if (r_m(x, "^CFI-1[012]")) return "fat";
    if (r_m(x, "^CFI-2[01]")) return "slim";
    if (r_m(x, "^CFI-7[01]")) return "pro";   /* 1.0.6: auch die zweite Pro-Baureihe CFI-71xx (Sep. 2025, PS5 Dev Wiki) */
    return "";
}
bool kern_modell_digital(arena *a, const char *m) { return r_m(a_gross(a, r_r(a, m ? m : "", "\\s", "")), "^CFI-\\d{4}B"); }
const char *kern_modell_reihe(const char *typ, bool digital)
{
    if (!strcmp(typ, "fat")) return digital ? T3("PS5 Digital Edition (erstes Modell)", "PS5 Digital Edition (original model)", "PS5 Digital Edition (первая модель)") : T3("PS5 (erstes Modell)", "PS5 (original model)", "PS5 (первая модель)");
    if (!strcmp(typ, "slim")) return digital ? "PS5 Slim Digital Edition" : "PS5 Slim";
    if (!strcmp(typ, "pro")) return "PS5 Pro";
    return T3("unbekannt", "unknown", "неизвестно");
}

/* NEU 1.0.6 (da_Chris86 28.10.2026): Modellzeile "CFI-7021 · Europa · seit Nov. 2024" statt "CFI-7021 B01Y".
 * Region aus den letzten beiden Ziffern, Datum aus der Baureihe - Quelle: PS5 Dev Wiki (SKU Models).
 * Unbekannte Nummern: nur die Nummer. Das Anhängsel nach dem Leerzeichen (z. B. "B01Y") sagt dem Nutzer nichts. */
const char *kern_modell_zeile(arena *a, const char *m)
{
    const char *x = a_gross(a, m ? m : "");
    htreffer t = h_mt(a, x, "^\\s*(CFI-(\\d)(\\d)(\\d\\d)[A-Z]*)");
    if (!t.ok) return m && m[0] ? m : "";
    const char *nr = t.gr[1];
    int reihe = (t.gr[2][0] - '0') * 10 + (t.gr[3][0] - '0'), reg = atoi(t.gr[4]);
    const char *region = NULL, *seit = NULL;
    if (reihe == 70 || reihe == 71) {   /* PS5 Pro: eigene Regionsnummern; 71 = zweite Baureihe */
        switch (reg) { case 0: region = "Japan"; break; case 2: region = T3("Australien", "Australia", "Австралия"); break; case 14: region = T3("Süd-/Mittelamerika", "South/Central America", "Южная/Центральная Америка"); break;
                       case 19: region = T3("USA/Kanada", "US/Canada", "США/Канада"); break; case 20: region = T3("Mexiko", "Mexico", "Мексика"); break; case 21: region = T3("Europa", "Europe", "Европа"); break;
                       case 22: region = T3("Südostasien/Korea", "Southeast Asia/Korea", "Юго-Восточная Азия/Корея"); break; }
        seit = reihe == 70 ? T3("Nov. 2024", "Nov 2024", "нояб. 2024") : T3("Sep. 2025", "Sep 2025", "сент. 2025");
    } else {
        switch (reg) { case 0: region = "Japan"; break; case 2: region = T3("Australien", "Australia", "Австралия"); break; case 8: region = T3("Osteuropa/Indien", "Eastern Europe/India", "Восточная Европа/Индия"); break;
                       case 9: region = "China"; break; case 14: region = T3("Süd-/Mittelamerika", "South/Central America", "Южная/Центральная Америка"); break; case 15: region = T3("USA/Kanada", "US/Canada", "США/Канада"); break;
                       case 16: region = T3("Europa", "Europe", "Европа"); break; case 18: region = T3("Südostasien/Korea", "Southeast Asia/Korea", "Юго-Восточная Азия/Корея"); break; }
        if (reihe == 10) seit = T3("Nov. 2020", "Nov 2020", "нояб. 2020");
        else if (reihe == 11) seit = "2021";
        else if (reihe == 12) seit = "2022";
        else if (reihe == 20) seit = T3("Nov. 2023", "Nov 2023", "нояб. 2023");
    }
    const char *z = nr;
    if (region) z = VERB(a, z, " · ", region);
    if (seit) z = VERB(a, z, T3(" · seit ", " · since ", " · с "), seit);
    /* Sonderedition 30 Jahre PlayStation (Slim und Pro): Endung B30 statt B01 (PS5 Dev Wiki, da_Chris86 28.10.2026) */
    if (h_m(x, "^\\s*CFI-\\d{4}[A-Z]*\\s*B30")) z = VERB(a, z, " · 30th Anniversary Edition");
    return z;
}

/* Klartext zum ausgelesenen Laufwerks-Status (nur lesend ermittelt)
 * NEU 1.0.6 (da_Chris86 28.10.2026): ohne Statuswerte - Titel vor dem Doppelpunkt, danach ein kurzer Satz
 * NEU 1.0.8 (da_Chris86 06.11.2026: "Der User soll feststellen können, ist mein Laufwerk gekoppelt, ist mein Laufwerk nicht gekoppelt"):
 * alle Werte 0..6 in Worten statt "Nicht sicher bestimmbar". Die Namen sind Sonys eigene: 0 PAIRED, 1 PAIRED_TO_ANOTHER, 2 NOT_PAIRED,
 * 3 REGISTER_INCOMPLETE, 4 DELETE_INCOMPLETE, 5 FACTORY_PAIRED, 6 FACTORY_PAIRED_TO_ANOTHER (earthonion/ddd_status). Gefragt wird ohne
 * die Kennung des Laufwerks - dann meldet eine online gekoppelte Slim/Pro 1 und eine ab Werk gekoppelte Slim 6 (ddd_status, README);
 * mit der Kennung meldet dieselbe Konsole 5 statt 6 (bc160201983/Troubleshoot-PS5-disc-drive-pairing, 09.10.2026). "TO_ANOTHER" heißt
 * also nicht "mit einer anderen Konsole" - ob ein Laufwerk schon woanders gekoppelt war, sagt keiner der Werte. */
const char *kern_laufwerk_text(kern *k)
{
    const char *typ = k->MODELL_TYP ? k->MODELL_TYP : "";
    if (!strcmp(typ, "fat")) {
        if (k->MODELL_DIGITAL) return T3("Keine Kopplung: Digital Edition ohne Laufwerk (erste PS5).", "No pairing: Digital Edition without disc drive (original PS5).", "Нет привязки: Digital Edition без дисковода (первая PS5).");
        return T3("Keine Kopplung nötig: fest eingebautes Laufwerk (erste PS5).", "No pairing needed: built-in disc drive (original PS5).", "Привязка не требуется: встроенный дисковод (первая PS5).");
    }
    if (!k->DDD_BEKANNT) return T3("Nicht abgefragt: Konnte nicht gelesen werden.", "Not queried: could not be read.", "Не удалось получить данные.");
    int s = k->DDD_STATUS;
    switch (s) {
    case 0: return T3("Gekoppelt: Diese Konsole ist mit einem Laufwerk gekoppelt.", "Paired: this console is paired with a disc drive.", "Дисковод привязан к этой консоли.");
    case 1: return T3("Online gekoppelt: Ein Laufwerk wurde online mit dieser Konsole gekoppelt.", "Paired online: a disc drive was paired online with this console.", "Дисковод привязан к этой консоли через интернет.");
    case 2: return T3("Keine Kopplung: Kein Laufwerk gekoppelt.", "No pairing: no disc drive is paired.", "Нет привязки: дисковод не привязан.");
    case 3: return T3("Koppeln nicht fertig: Das Koppeln wurde begonnen, aber nicht abgeschlossen.", "Pairing not finished: pairing was started but not completed.", "Привязка начата, но не завершена.");
    case 4: return T3("Entkoppeln nicht fertig: Das Entkoppeln wurde begonnen, aber nicht abgeschlossen.", "Unpairing not finished: unpairing was started but not completed.", "Отвязка начата, но не завершена.");
    case 5: case 6: return T3("Ab Werk gekoppelt: Die Konsole kam mit gekoppeltem Laufwerk aus dem Werk.", "Factory paired: the console left the factory with its disc drive paired.", "Заводская привязка: дисковод привязан на заводе.");
    }
    return T3("Nicht abgefragt: Konnte nicht gelesen werden.", "Not queried: could not be read.", "Не удалось получить данные.");
}
kopplungsart kern_kopplungs_stufe(kern *k)
{
    if (k->MODELL_TYP && !strcmp(k->MODELL_TYP, "fat")) return KOPPLUNG_KEINE;
    if (!k->DDD_BEKANNT) return KOPPLUNG_NICHT_AUSLESBAR;
    switch (k->DDD_STATUS) {
    case 0: case 1: case 5: case 6: return KOPPLUNG_BESTAETIGT;
    case 2: return KOPPLUNG_KEINE;
    case 3: case 4: return KOPPLUNG_UNKLAR;   /* 1.0.8: begonnen, aber nicht fertig (gelb) */
    }
    return KOPPLUNG_NICHT_AUSLESBAR;
}
const char *kern_kopplungs_text(kern *k) { return VERB(k->a, kern_laufwerk_text(k), T3(" Das Programm fasst die Kopplung nie an.", " The program never touches the pairing.", " Программа никогда не изменяет привязку.")); }

