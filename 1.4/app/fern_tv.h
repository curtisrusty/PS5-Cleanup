/* PS5 Cleanup - Bedienung im Browser
 * Copyright (C) 2026 da_Chris86 - Lizenz: GPL-3.0-or-later
 *
 * fern_tv.h - NEU 1.1 (da_Chris86 15.11.2026 20:17: "Ich möchte, dass die Browsersteuerung genauso funktioniert und genauso ausschaut
 * wie auf der App"; 20:26: "1.0.10 war auch ein Abbild von der App"): was der Fernseher gerade zeigt, als Daten für die Browserseite.
 * Die Seite (fern_seite.html) baut daraus dasselbe Bild in HTML (kein Fernsehbild, kein Steuerkreuz - da_Chris86 08.11.2026) und schickt
 * dieselben Tasten bzw. Klicks zurück (fd_befehl: "taste", "klick", ...). Die Texte kommen aus denselben Funktionen wie am Fernseher.
 * Wird von app.c eingebunden (vor fd_zustand_json); alles static.
 */

/* welche Seite der Fernseher zeigt (wie zeichnen()) */
static const char *fd_schirm(bool *dialog)
{
    *dialog = false;
    if (!laeuft || ende_kommt || ((nach_aktion == 1 || nach_aktion == 2) && G.art != D_FERTIG)) return "leise";   /* 1.4: auch nach ○ halten (PS5-Test 22:56: kurz "antwortet nicht") */   /* NEU 1.4: nach der letzten Antwort keine Seite mehr (Startseite blitzte auf) */
    if (RM.offen && G.art != D_FERTIG && !G.beschaeftigt) return "rm";
    if (G.art == D_FERTIG) return RM.offen ? "rm" : "fertig";
    if (KB.auto_an && G.art != D_KEINER && !G.beantwortet && (G.art == D_TEXT || G.art == D_WAHL)) return "arbeit";
    if (komplett_frage()) return "komplett";
    if (bestaetigen_aktiv()) return "best";
    if (G.art == D_WAHL || G.art == D_FEHLER) return "frage";
    *dialog = G.art != D_KEINER;
    if (G.beschaeftigt) return loeschseite ? "loeschen" : (auftrag_jetzt == AUF_SUCHEN && !nach_loeschen) ? "suche" : "arbeit";
    if (GESUCHT && AUSWAHL_OFFEN && ablauf_verbunden(&A)) return "liste";
    return GESUCHT && ablauf_verbunden(&A) ? "nachher" : "start";
}
static void fj_paar(cJSON *a, const char *k, const char *v) { cJSON *z = cJSON_CreateObject(); fj_s(z, "k", k); fj_s(z, "v", v); cJSON_AddItemToArray(a, z); }

/* drei Zeilen oben rechts auf der Startseite (start_oben11): art 0 Glas, 1 grün, 2 gold, 3 noch offen; sym; bild 0-5 (Konsole) oder -1 */
static void fd_chips(cJSON *t)
{
    cJSON *c = cJSON_AddArrayToObject(t, "chips");
    bool fertig = GESUCHT && ablauf_verbunden(&A);
    #define CHIP(art_, sym_, bild_, ti_, un_) do { cJSON *z_ = cJSON_CreateObject(); fj_n(z_, "a", art_); fj_s(z_, "sym", sym_); fj_n(z_, "b", bild_); fj_s(z_, "t", ti_); fj_s(z_, "u", un_); cJSON_AddItemToArray(c, z_); } while (0)
    {
        const char *reihe = K->MODELL_TYP[0] ? kern_modell_reihe(K->MODELL_TYP, K->MODELL_DIGITAL) : T3("Unbekanntes Modell", "Unknown model", "Неизвестная модель");
        bool lw = strcmp(K->MODELL_TYP, "fat") ? kern_kopplungs_stufe(K) == KOPPLUNG_BESTAETIGT : false;
        const char *titel = lw ? VERB(fa, reihe, T3(" mit Laufwerk", " with disc drive", " с дисководом")) : reihe;
        const char *nr = KI.modell[0] ? a_kopie_n(fa, KI.modell, strcspn(KI.modell, " ")) : T3("Modell nicht erkannt", "Model not detected", "Модель не определена");
        const bild11 *kb = konsole_bild11(); int bi = kb->px ? (int)(kb - b11_kon) : -1;
        CHIP(0, "KONSOLE", bi, titel, KI.firmware[0] ? VERB(fa, nr, " · Firmware ", KI.firmware) : nr);
    }
    {
        kopplungsart ks = kern_kopplungs_stufe(K);
        if (ks == KOPPLUNG_BESTAETIGT) CHIP(1, "SCHILD_HAKEN", -1, T3("Laufwerk gekoppelt", "Disc drive paired", "Дисковод привязан"), T3("bleibt immer geschützt", "always stays protected", "Всегда защищён"));
        else { const char *tt = kern_laufwerk_text(K), *dp = strstr(tt, ": "); CHIP(ks == KOPPLUNG_KEINE ? 0 : 3, "SCHEIBE", -1, dp ? a_kopie_n(fa, tt, (size_t)(dp - tt)) : tt, T3("wird nie verändert", "never changed", "Не изменяется")); }
    }
    {
        const char *warn = NULL, *jb = fertig && !G.beschaeftigt ? kern_jailbreak_erkannt(K, fa, &warn) : NULL;
        if (!fertig || G.beschaeftigt) CHIP(3, G.beschaeftigt ? "LAEDT" : "JAILBREAK", -1, "Jailbreak", G.beschaeftigt ? T3("wird erkannt …", "being detected …", "Определение …") : T3("noch nicht geprüft", "not checked yet", "Ещё не проверено"));
        else if (!jb) CHIP(0, "JAILBREAK", -1, "Jailbreak", T3("kein Einstieg gefunden", "no entry found", "Точка входа не найдена"));
        else {
            sliste nm = r_split(fa, jb, ", "); const char *erst = nm.n ? nm.e[0] : jb, *kurz, *ueber = jb_ueber11(erst, &kurz);
            const char *unter = VERB(fa, kurz, " · ", nm.n > 1 ? a_fmt(fa, T3("bleibt geschützt · %d weitere erkannt", "stays protected · %d more detected", "Защищено · обнаружено ещё: %d"), nm.n - 1) : T3("bleibt geschützt", "stays protected", "Остаётся защищённым"));
            CHIP(2, "SCHILD_HAKEN", -1, VERB(fa, "Jailbreak ", ueber), unter);
        }
    }
    #undef CHIP
}
/* Nachschauen läuft (start_suche11) */
static void fd_suche(cJSON *t)
{
    cJSON *s = cJSON_AddObjectToObject(t, "suche");
    int schritt = K->SUCHE_SCHRITT, ort = K->SUCHE_ORT;
    if (schritt < 0) schritt = 0; if (schritt > KERN_SUCHE_SCHRITTE) schritt = KERN_SUCHE_SCHRITTE;
    int pz = suche_pz11_jetzt;   /* NEU 1.1 (16.11.2026): wie am Fernseher (dort gemessen) */
    fj_n(s, "pz", pz); fj_n(s, "teil", K->SUCHE_TEIL); fj_b(s, "pruef", schritt == 0); fj_b(s, "ab", K->abbruch); fj_b(s, "abbr", A.abbrechbar);   /* NEU 1.3: TV-App zeigt "Abbrechen" wie am Fernseher */
    Uint32 ms = SDL_GetTicks() - arbeit_seit; const char *rz = T3("wird gezählt …", "estimating …", "Оценка времени …");
    if (suche_rest11_ok && pz >= 15 && ms > 1500) { long rest = (long)((double)ms * (100 - pz) / pz / 1000.0) + 1; rz = rest >= 60 ? a_fmt(fa, T3("noch etwa %ld Min.", "about %ld min left", "Осталось около %ld мин."), (rest + 30) / 60) : a_fmt(fa, T3("noch etwa %ld Sek.", "about %ld s left", "Осталось около %ld сек."), rest); }
    fj_s(s, "rest", rz);
    speicher11 sp = speicher11_holen();
    cJSON *lw = cJSON_AddArrayToObject(s, "lw");
    for (int o = 0; o < 4; o++) if (sp.da[o]) {
        int zu; float an;
        if (o == ORT_INTERN)   /* Codex-Prüfung 347 (P3): wie am Fernseher - nie rückwärts */ { zu = schritt >= KERN_SUCHE_SCHRITTE - 1 ? 2 : 1; an = pz / 100.f; }
        else if (o == ORT_STICK) { zu = schritt > 8 ? 2 : 1; an = zu == 2 ? 1.f : pz / 100.f; }
        else { zu = schritt > 7 ? 2 : 1; an = zu == 2 ? 1.f : pz / 100.f; }
        if (ort == o && zu == 0) zu = 1;
        if (an > 1.f) an = 1.f;
        cJSON *z = cJSON_CreateObject(); fj_s(z, "n", ort_name11(o, sp.usb_n)); fj_s(z, "g", kern_groesse_text(fa, sp.ges[o])); fj_n(z, "zu", zu); fj_n(z, "an", an);
        cJSON_AddItemToArray(lw, z);
    }
    fj_n(s, "gef", schritt > 0 && K->bau.n > 0 ? K->bau.n : 0); fj_s(s, "eintr", EINTRAEGE(K->bau.n > 0 ? K->bau.n : 0));
}
/* "Wusstest du?" - dieselbe Auswahl wie wusstest11 */
static void fd_wusstest(cJSON *t, int art)
{
    const char *w = NULL, *s = NULL; wusstest_wahl(art, &w, &s);
    cJSON *x = cJSON_AddObjectToObject(t, "wusstest"); fj_s(x, "w", w); fj_s(x, "s", s);
}
/* nach dem Nachschauen (start_nachher11) */
static void fd_nachher(cJSON *t)
{
    cJSON *x = cJSON_AddObjectToObject(t, "nachher");
    long long ges[8] = { 0 }; int anz[8] = { 0 }; bool alle_da = true, da_k[8] = { 0 }; long long summe = 0;
    for (int ki = 0; ki < KAT_ANZ; ki++) {
        int k = ALLE_KAT[ki]; kblock *b = NULL; int nb = kern_bloecke(K, fa, k, SORT_AZ, &b);
        anz[k] = kern_anzahl(K, k); da_k[k] = true;
        for (int i = 0; i < nb; i++) { if (!b[i].groesse_da) alle_da = da_k[k] = false; else ges[k] += b[i].bytes; }
        summe += ges[k];
    }
    bool zl = zaehlen_laeuft();
    speicher11 sp = speicher11_holen(); const char *orte = NULL;
    for (int o = 0; o < 4; o++) if (sp.da[o]) orte = orte ? VERB(fa, orte, o == 3 ? T3(" und ", " and ", " и ") : ", ", ort_name11(o, sp.usb_n)) : ort_name11(o, sp.usb_n);
    fj_s(x, "zusatz", VERB(fa, orte ? orte : "", T3(" · nichts wurde verändert", " · nothing was changed", " · ничего не изменено")));
    fj_s(x, "gross", VERB(fa, !alle_da && !zl ? T3("mind. ", "min. ", "не менее ") : "", kern_groesse_text(fa, summe)));
    fj_b(x, "zaehlt", !alle_da && zl);
    cJSON *ka = cJSON_AddArrayToObject(x, "k");
    for (int ki = 0; ki < KAT_ANZ; ki++) {
        int k = ALLE_KAT[ki];
        cJSON *z = cJSON_CreateObject(); fj_n(z, "k", k); fj_n(z, "bi", kat_index11(k)); fj_s(z, "n", kern_kat_name(k));
        fj_s(z, "g", !anz[k] ? "–" : (da_k[k] || !zl) ? kern_groesse_text(fa, ges[k]) : T3("zählt …", "counting …", "Подсчёт …"));
        fj_s(z, "z", !anz[k] ? T3("keine", "none", "Нет") : a_fmt(fa, anz[k] == 1 ? T3("%d Eintrag", "%d entry", "Элементов: %d") : T3("%d Einträge", "%d entries", "Элементов: %d"), anz[k]));
        cJSON_AddItemToArray(ka, z);
    }
}
/* Tafel "Optionen" (optionen11) */
static void fd_optionen(cJSON *t)
{
    cJSON *x = cJSON_AddObjectToObject(t, "optionen");
    int ids[10], n = opt_ids11(ids);
    fj_n(x, "f", opt_fokus < n ? opt_fokus : n - 1);
    cJSON *z = cJSON_AddArrayToObject(x, "z");
    for (int i = 0; i < n; i++) {
        const char *t1 = "", *t2 = ""; char a[64];
        switch (ids[i]) {
        case OP_SPRACHE: t1 = T3("Sprache", "Language", "Язык"); t2 = T3("Deutsch", "English", "Русский"); break;
        case OP_TEST: t1 = T3("Testmodus", "Test mode", "Тестовый режим");
#ifdef NUR_LESEN
            t2 = T3("diese Testversion schaut immer nur nach", "this test version only ever looks", "Эта тестовая версия только сканирует");
#else
            t2 = testmodus ? T3("an – es wird nur angeschaut", "on – only looking", "Вкл. — только сканирование") : T3("aus – Löschen ist möglich", "off – deleting is possible", "Выкл. — удаление возможно");
#endif
            break;
        case OP_NOCHMAL: t1 = T3("Nochmal nachschauen", "Scan again", "Повторить сканирование"); t2 = T3("sucht alles noch einmal", "searches everything again", "Повторное сканирование всех данных"); break;
        case OP_SORT: t1 = T3("Reihenfolge", "Order", "Порядок"); t2 = sortierung == SORT_AZ ? "A–Z" : T3("größte zuerst", "largest first", "Сначала крупные"); break;
        case OP_ORDNER: t1 = T3("Ordner anzeigen", "Show folders", "Показать папки"); t2 = ordner_zeigen ? T3("an – im Kasten rechts", "on – in the box on the right", "Вкл. — в панели справа") : T3("aus", "off", "Выкл."); break;
        case OP_BROWSER: t1 = T3("Bedienung im Browser", "Browser control", "Управление в браузере"); if (fern_an()) { fern_adresse(a, sizeof a); t2 = VERB(fa, T3("an · ", "on · ", "Вкл. · "), txt_beginnt(a, "http://") ? a + 7 : a); } else t2 = T3("nicht verfügbar", "not available", "Недоступно"); break;
        case OP_PROT: t1 = T3("Protokoll speichern", "Save log", "Сохранить журнал");   /* 1.4 (da_Chris86 25.11.2026: ohne USB-Laufwerk stand trotzdem "auf das USB-Laufwerk") */
            t2 = prot_stick_f ? T3("schon auf dem USB-Laufwerk · □ ansehen", "already on the USB drive · □ view", "Уже на USB-накопителе · □ просмотр")
               : plattform_stick_ordner() ? T3("auf das USB-Laufwerk · □ ansehen", "to the USB drive · □ view", "На USB-накопитель · □ просмотр")
               : T3("geht mit USB-Laufwerk – keins steckt · □ ansehen", "needs a USB drive – none plugged in · □ view", "Требуется USB-накопитель · □ просмотр"); break;
        case OP_APP: app_opt_texte(&t1, &t2); break;   /* NEU 1.4 */
        case OP_DEINST: t1 = T3("PS5 Cleanup deinstallieren", "Uninstall PS5 Cleanup", "Удалить PS5 Cleanup"); t2 = (GESUCHT && ablauf_verbunden(&A)) ? T3("Programm, eigene Daten, Kachel und App – mit Rückfrage", "program, its data, tile and app – asks first", "Программа, её данные, плитка и приложение — с подтверждением") : T3("schaut zuerst kurz nach, dann kommt die Rückfrage", "scans first, then asks", "Сначала сканирование, затем подтверждение"); break;
        default: t1 = T3("Rückmeldung geben", "Give feedback", "Оставить отзыв"); t2 = T3("Direkt senden · ohne Internet per QR-Code", "Send directly · without internet via QR code", "Отправить напрямую · без интернета через QR-код"); break;
        }
        cJSON *r = cJSON_CreateObject(); fj_n(r, "id", ids[i]); fj_s(r, "t1", t1); fj_s(r, "t2", t2); cJSON_AddItemToArray(z, r);
    }
    char un[32]; upd_holen(un, sizeof un);
    fj_s(x, "info", VERB(fa, "Version ", VERSION_NUMMER, T3(" · von da_Chris86", " · by da_Chris86", " · автор da_Chris86")));
    if (un[0]) { fj_s(x, "un", un); fj_s(x, "ort", VERB(fa, T3("Kommt dorthin, wo PS5 Cleanup jetzt liegt: ", "Goes where PS5 Cleanup is now: ", "Будет сохранено туда, где сейчас PS5 Cleanup: "), upd_ort_name())); fj_s(x, "ortn", upd_ort_name()); }   /* ortn: Nachtprüfung 16.11.2026 - kurze Zeile wie am Fernseher */
}
/* Update-Fenster (upd_dialog11) */
static void fd_update(cJSON *t)
{
    cJSON *x = cJSON_AddObjectToObject(t, "upd");
    char un[32]; upd_holen(un, sizeof un);
    int st = __atomic_load_n(&UPD.stand, __ATOMIC_ACQUIRE);
    fj_n(x, "st", st); fj_n(x, "f", UPD.fokus); fj_s(x, "un", un); fj_s(x, "alt", VERSION_NUMMER);
    fj_s(x, "ort", VERB(fa, upd_ort_name(), T3(" – dort, wo PS5 Cleanup jetzt liegt", " – where PS5 Cleanup is now", " — там, где сейчас PS5 Cleanup")));
    fj_b(x, "ab", upd_alte_elf(fa)[0] != 0);   /* NEU 1.3: alte Programmdatei eindeutig bekannt - nur dann "Ja, ersetzen" */
    if (st == 2) { fj_s(x, "ziel", UPD.ziel); fj_s(x, "datei", UPD.datei); fj_b(x, "da", UPD.schon_da); fj_s(x, "ai", UPD.altinfo); }
    if (st == 3) fj_s(x, "grund", UPD.grund);
}
/* Rückmeldung (schirm_rueckmeldung) */
static void fd_rm(cJSON *t)
{
    cJSON *x = cJSON_AddObjectToObject(t, "rm");
    rueckmeldung r = rueckmeldung_daten();
    bool komplett = K->KOMPLETT_LAUF, neustart = RM.aktion == 2 || (RM.aktion == 1 && neustart_pflicht);
    int netz = __atomic_load_n(&RM.netz, __ATOMIC_ACQUIRE), sd = __atomic_load_n(&RM.senden, __ATOMIC_ACQUIRE);
    bool offline = RM.offline || netz == 2, geloescht = r.s == 2;
    fj_n(x, "aktion", RM.aktion); fj_n(x, "f", RM.fokus); fj_n(x, "w", RM.wertung); fj_s(x, "text", RM.text);
    fj_n(x, "gr", RM.grund); fj_n(x, "gf", RM.gfokus);   /* NEU 1.3: Grund bei "Nein" */
    { cJSON *gn = cJSON_AddArrayToObject(x, "gn"); for (int i = 1; i <= 4; i++) cJSON_AddItemToArray(gn, cJSON_CreateString(rm_grund_name(i))); }
    fj_n(x, "netz", netz); fj_n(x, "sd", sd); fj_b(x, "offline", offline); fj_b(x, "neustart", neustart);
    if (RM.aktion) fj_s(x, "chip", VERB(fa, komplett ? T3("nach „Alles bereinigen“", "after \"Clean up everything\"", "после «Очистить всё»") : T3("nach „Selbst auswählen“", "after \"Choose yourself\"", "после «Выбрать вручную»"), " · ", neustart ? T3("Neu starten", "Restart", "Перезапустить") : T3("Beenden", "Quit", "Выйти")));
    fj_s(x, "nt", netz == 0 ? T3("Internet wird geprüft …", "Checking internet …", "Проверка интернета …") : offline && netz == 1 ? T3("Senden ging nicht", "Sending failed", "Не удалось отправить") : netz == 1 ? T3("Internet verbunden", "Internet connected", "Интернет подключён") : T3("Kein Internet", "No internet", "Нет интернета"));
    const char *aktt = RM.aktion == 0 ? T3("zurück", "back", "назад") : neustart ? T3("neu starten", "restart", "перезапустить") : T3("beenden", "quit", "выйти");
    fj_s(x, "aktt", aktt);
    bool kp = geloescht && komplett;
    if (!offline) {
        fj_s(x, "titel", !geloescht ? T3("Wie läuft PS5 Cleanup bei dir?", "How is PS5 Cleanup doing for you?", "Как у вас работает PS5 Cleanup?") : komplett ? T3("Ist die PS5 jetzt sauber?", "Is the PS5 clean now?", "PS5 теперь очищена?") : T3("Hat alles geklappt?", "Did everything work?", "Всё получилось?"));
        const char *sz = !geloescht ? T3("Bis jetzt wurde nichts gelöscht.", "Nothing has been deleted so far.", "Пока ничего не удалено.") : komplett ? VERB(fa, T3("Du hast die interne SSD", "You cleaned the internal SSD", "Вы очистили внутренний SSD"), A.leeren_m2 ? T3(" und die M.2-SSD", " and the M.2 SSD", " и SSD M.2") : "", T3(" komplett bereinigt.", " completely.", " полностью."))
                                  : rm_satz_selbst(&r);
        fj_s(x, "satz", VERB(fa, sz, T3(" Deine Rückmeldung zeigt, wie PS5 Cleanup auf anderen Konsolen läuft – auch wenn alles gut ging.", " Your feedback shows how PS5 Cleanup runs on other consoles – even if everything went well.", " Ваш отзыв поможет понять, как PS5 Cleanup работает на других консолях, даже если всё прошло успешно.")));
        fj_s(x, "ja", kp ? T3("Ja, alles sauber", "Yes, all clean", "Да, всё очищено") : T3("Ja, alles gut", "Yes, all good", "Да, всё хорошо"));
        fj_s(x, "ja2", kp ? T3("Auf den gewählten Laufwerken ist alles weg", "Everything on the chosen drives is gone", "Все данные на выбранных накопителях удалены") : T3("Alles Ausgewählte ist weg", "Everything selected is gone", "Всё выбранное удалено"));
        fj_s(x, "nein", kp ? T3("Nein, etwas ist noch da", "No, something is still there", "Нет, что-то осталось") : T3("Nein, etwas hat nicht geklappt", "No, something did not work", "Нет, что-то не получилось"));
        fj_s(x, "hw", RM.aktion == 0 ? T3("Danach geht es zurück zum Ergebnis.", "Afterwards you return to the result.", "Затем вы вернётесь к результатам.")
                      : neustart ? T3("Du hast „Neu starten“ gewählt – die PS5 startet danach neu, mit oder ohne Rückmeldung.", "You chose \"Restart\" – the PS5 restarts afterwards, with or without feedback.", "Вы выбрали «Перезапустить» — PS5 перезапустится независимо от отправки отзыва.")
                                 : T3("Du hast „Beenden“ gewählt – PS5 Cleanup beendet sich danach, mit oder ohne Rückmeldung.", "You chose \"Quit\" – PS5 Cleanup quits afterwards, with or without feedback.", "Вы выбрали «Выйти» — PS5 Cleanup завершит работу независимо от отправки отзыва."));
    } else {
        fj_s(x, "titel", T3("Rückmeldung per Handy", "Feedback via phone", "Отзыв через телефон"));
        fj_s(x, "satz", RM.offline && netz == 1 ? T3("Direkt senden hat gerade nicht geklappt. Deine Rückmeldung geht trotzdem – über dein Handy.", "Sending directly did not work just now. Your feedback still works – via your phone.", "Не удалось отправить отзыв напрямую. Вы можете отправить его через телефон.")
                                                : T3("Die PS5 ist gerade nicht mit dem Internet verbunden. Deine Rückmeldung geht trotzdem – über dein Handy.", "The PS5 is not connected to the internet right now. Your feedback still works – via your phone.", "PS5 сейчас не подключена к интернету. Вы можете отправить отзыв через телефон."));
        fj_s(x, "link", rueckmeldung_link(fa, &r));
        {   /* derselbe QR-Code wie am Fernseher (rueckmeldung_qr): Zeilen aus 0/1 */
            int qn = rueckmeldung_qr(&r);
            if (qn > 0) { char *q = a_hole(fa, (size_t)qn * (size_t)(qn + 1) + 1); size_t p = 0;
                for (int j = 0; j < qn; j++) { for (int i = 0; i < qn; i++) q[p++] = qrcodegen_getModule(qr_bild, i, j) ? '1' : '0'; q[p++] = j + 1 < qn ? '/' : 0; }
                fj_s(x, "qr", q); }
        }
        fj_s(x, "knopf", RM.aktion == 0 ? T3("Zurück", "Back", "Назад") : neustart ? T3("Neu starten", "Restart", "Перезапустить") : T3("Beenden", "Quit", "Выйти"));
        fj_s(x, "qr_hw", neustart ? T3("Das Protokoll ist zu groß für den Code – es bleibt auf dem USB-Laufwerk. Freiwillig – du kannst auch einfach neu starten.", "The log is too big for the code – it stays on the USB drive. Optional – you can simply restart.", "Журнал слишком велик для QR-кода — он останется на USB-накопителе. Отзыв необязателен — можно просто перезапустить PS5.") : T3("Das Protokoll ist zu groß für den Code – es bleibt auf dem USB-Laufwerk. Freiwillig – du kannst auch einfach weitermachen.", "The log is too big for the code – it stays on the USB drive. Optional – you can simply carry on.", "Журнал слишком велик для QR-кода — он останется на USB-накопителе. Отзыв необязателен — можно просто продолжить."));
    }
    cJSON *kv = cJSON_AddArrayToObject(x, "kv");
    const char *reihe = K->MODELL_TYP[0] ? kern_modell_reihe(K->MODELL_TYP, K->MODELL_DIGITAL) : "PS5";
    fj_paar(kv, T3("Konsole", "Console", "Консоль"), VERB(fa, reihe, r.modell[0] ? VERB(fa, " · ", r.modell) : ""));
    fj_paar(kv, "Firmware", VERB(fa, r.fw[0] ? r.fw : T3("unbekannt", "unknown", "неизвестно"), r.sl[0] ? T3(" · Sprache ", " · language ", " · язык ") : "", r.sl));   /* NEU 1.4: Systemsprache */
    fj_paar(kv, "PS5 Cleanup", VERB(fa, "Version ", VERSION_NUMMER, " · ", rm_bt_text(r.bt[0])));   /* NEU 1.4: Bedienung */
    fj_paar(kv, T3("Art", "Type", "Тип"), komplett ? T3("Alles bereinigen", "Clean up everything", "Очистить всё") : T3("Selbst ausgewählt", "Selected yourself", "Выбрано вручную"));
    if (komplett) fj_paar(kv, T3("Laufwerke", "Drives", "Накопители"), VERB(fa, T3("Interne SSD", "Internal SSD", "Внутренний SSD"), A.leeren_m2 ? ", M.2-SSD" : "", A.leeren_usb ? T3(", erweiterter Speicher", ", extended storage", ", расширенное хранилище") : ""));
    fj_paar(kv, T3("Ergebnis", "Result", "Результат"), a_fmt(fa, T3("%d gelöscht · %d Fehler", "%d deleted · %d errors", "Удалено: %d · Ошибок: %d"), rm_geloescht(&r), r.f));
    fj_paar(kv, T3("Freigeräumt", "Freed", "Освобождено"), groesse_von(fa, A.rm_frei.Bytes, A.rm_frei.Gekappt));
    fj_paar(kv, T3("Nachschauen", "Scan", "Сканирование"), dauer_text(r.t));   /* 1.3: Dauer des Nachschauens (wie app.c) */
    if (!offline) fj_paar(kv, T3("Protokoll", "Log", "Журнал"), VERB(fa, T3("mit Spiel-/App-Namen · ", "with game/app names · ", "с названиями игр и приложений · "), kern_groesse_text(fa, (long long)RM.prot_bytes)));
    if (!offline) fj_paar(kv, T3("Deine Antwort", "Your answer", "Ваш ответ"), RM.wertung ? (RM.grund ? VERB(fa, T3("Nein · ", "No · ", "Нет · "), rm_grund_name(RM.grund)) : kp ? T3("Nein, etwas ist noch da", "No, something is still there", "Нет, что-то осталось") : T3("Nein, etwas hat nicht geklappt", "No, something did not work", "Нет, что-то не получилось")) : (kp ? T3("Ja, alles sauber", "Yes, all clean", "Да, всё очищено") : T3("Ja, alles gut", "Yes, all good", "Да, всё хорошо")));
    if (!offline && RM.text[0]) fj_paar(kv, T3("Dein Text", "Your note", "Ваш комментарий"), text_geschwaerzt(fa, RM.text));   /* Codex-Prüfung 359: wie gesendet */
    if (!offline && r.hg[0]) fj_paar(kv, T3("Im Hintergrund", "In background", "В фоновом режиме"), r_r(fa, r.hg, ",", ", "));   /* NEU 1.3 (wie app.c) */
    if (sd) {
        fj_s(x, "s1", sd == 2 ? T3("Rückmeldung gesendet – danke!", "Feedback sent – thank you!", "Отзыв отправлен — спасибо!") : sd == 3 ? T3("Senden hat nicht geklappt", "Sending did not work", "Не удалось отправить") : T3("Wird gesendet …", "Sending …", "Отправка …"));
        fj_s(x, "s2", sd == 2 ? (RM.aktion == 2 || neustart ? T3("Die PS5 startet in 3 Sekunden neu …", "The PS5 restarts in 3 seconds …", "PS5 перезапустится через 3 секунды …") : RM.aktion == 1 ? T3("PS5 Cleanup beendet sich gleich …", "PS5 Cleanup quits in a moment …", "PS5 Cleanup скоро завершит работу …") : T3("Gleich geht es zurück.", "Returning in a moment.", "Скоро вернёмся назад."))
                       : sd == 3 ? T3("Kein Problem – gleich erscheint der QR-Code fürs Handy.", "No problem – the QR code for your phone appears in a moment.", "Сейчас появится QR-код для телефона.") : T3("Bitte kurz warten.", "Please wait a moment.", "Подождите немного."));
    }
}
/* Speicher danach (speicher_danach11): je Laufwerk Name, gesamt, frei danach, was frei wird */
static void fd_speicher_danach(cJSON *x, const long long *weg)
{
    speicher11 sp = speicher11_holen();
    cJSON *a = cJSON_AddArrayToObject(x, "sd");
    for (int o = 0; o < 4; o++) if (sp.da[o] && (o == 0 || weg[o] > 0)) {
        long long ges = sp.ges[o], jetzt = sp.frei[o] < ges ? sp.frei[o] : ges, frei = sp.frei[o] + weg[o]; if (frei > ges) frei = ges;
        cJSON *z = cJSON_CreateObject(); fj_s(z, "n", ort_name11(o, sp.usb_n)); fj_s(z, "frei", speicher_frei_text(jetzt, frei));   /* PS5-Test 17:58: jetzt → danach */
        if (weg[o] > 0) fj_s(z, "plus", VERB(fa, " · +", kern_groesse_text(fa, weg[o])));
        fj_n(z, "belegt", ges > 0 ? (double)(ges - frei) / (double)ges : 0); fj_n(z, "weg", ges > 0 ? (double)weg[o] / (double)ges : 0);
        cJSON_AddItemToArray(a, z);
    }
}
/* Alles bereinigen (schirm_komplett11) */
static void fd_komplett(cJSON *t)
{
    komplett_vorbereiten();
    cJSON *x = cJSON_AddObjectToObject(t, "kb");
    speicher11 sp = speicher11_holen();
    int orte[3] = { ORT_INTERN, ORT_M2, ORT_USB }, n = 0;
    long long frei_ges = 0; int anz_ges = 0; const char *wo = T3("Interne SSD", "Internal SSD", "Внутренний SSD");
    long long weg[4] = { 0, 0, 0, 0 };
    cJSON *ol = cJSON_AddArrayToObject(x, "orte");
    for (int i = 0; i < 3; i++) {
        int o = orte[i]; if (o != ORT_INTERN && !KB.da[o]) continue;
        int an_n = 0, sp_n = 0; long long b = o == ORT_INTERN ? komplett_bytes_wahl(o, &an_n, &sp_n) : komplett_bytes(o, &an_n, &sp_n);   /* 1.3: wie app.c */
        bool an = o == ORT_INTERN || KB.leeren[o];
        if (an) { int wn = 0; long long wb = komplett_bytes_wahl(o, &wn, NULL); frei_ges += wb; anz_ges += wn; weg[o] = wb; if (o != ORT_INTERN) wo = VERB(fa, wo, T3(" und ", " and ", " и "), ort_name11(o, sp.usb_n)); }   /* 1.1: wie am Fernseher */
        cJSON *z = cJSON_CreateObject(); fj_s(z, "n", ort_name11(o, sp.usb_n)); fj_b(z, "fest", o == ORT_INTERN); fj_b(z, "an", an);
        fj_s(z, "u", komplett_unter(o, an_n, sp_n, b));   /* 1.1: wie am Fernseher (mit den Spielen) */
        cJSON_AddItemToArray(ol, z); n++;
    }
    fj_n(x, "f", KB.fokus); fj_s(x, "warn", komplett_warnung());   /* 1.1 */
    fj_s(x, "frei", VERB(fa, kv_voll ? T3("etwa ", "about ", "около ") : T3("mindestens ", "at least ", "не менее "), kern_groesse_text(fa, frei_ges)));
    fj_s(x, "wo", VERB(fa, wo, " · ", a_fmt(fa, "%d", anz_ges), EINTRAEGE(anz_ges)));
    const char *jn = kopf_jb_name();
    fj_s(x, "bleibt", VERB(fa, T3("Laufwerkskopplung, Lizenzen und Konten, Systemsoftware", "Disc drive pairing, licenses and accounts, system software", "Привязка дисковода, лицензии и учётные записи, системное ПО"),
                       jn ? VERB(fa, T3(", Jailbreak ", ", jailbreak ", ", джейлбрейк "), jn) : "", T3(", der Bereich Jailbreak und alles auf dem USB-Laufwerk.", ", the jailbreak area and everything on the USB drive.", ", раздел джейлбрейка и все данные на USB-накопителе.")));
    pthread_mutex_lock(&G.m); char ein[sizeof G.eingabe]; utf8_kopie_roh(ein, sizeof ein, G.eingabe); pthread_mutex_unlock(&G.m);
    fj_s(x, "eingabe", ein); fj_b(x, "passt", eingabe_passt()); fj_s(x, "wort", T("LÖSCHEN", "DELETE"));
    fd_speicher_danach(x, weg);
}
/* Bestätigen (schirm_bestaetigen): nach Bereichen wie am Fernseher, was bleibt, Speicher danach */
static void fd_best(cJSON *t)
{
    cJSON *x = cJSON_AddObjectToObject(t, "best");
    static const int KO[8] = { 1, 6, 2, 3, 4, 5, 7, 0 };
    int nmax = 0; for (int i = 0; i < K->Funde.n; i++) if (((eintrag *)K->Funde.e[i])->Wahl) nmax++;
    b_zeile *gz[8]; int gn[8] = { 0 }; long long weg[4] = { 0, 0, 0, 0 }; bool jb_gew = false, jb_da = false;
    for (int g = 0; g < 8; g++) gz[g] = a_hole(fa, sizeof(b_zeile) * (size_t)(nmax + 1));
    for (int i = 0; i < K->Funde.n; i++) {
        eintrag *f = K->Funde.e[i]; if (f->Jailbreak) jb_da = true;
        if (!f->Wahl || f->Gesperrt) continue;
        if (f->Jailbreak) jb_gew = true;
        int g = 7; for (int j = 0; j < 8; j++) if (KO[j] == f->Kat) g = j;
        groesse *gr = kern_eintrag_groesse_in(K, fa, f, true);
        gz[g][gn[g]++] = (b_zeile){ f, gr ? gr->Bytes : -1, gr != NULL, gr ? gr->Gekappt : false };
        if (gr) { int o = anzeige_ort(f); if (o >= 0 && o < 4) weg[o] += gr->Bytes; }
    }
    fj_s(x, "titel", tippen_aktiv() ? T3("Alles wird gelöscht", "Everything will be deleted", "Всё будет удалено") : T3("Das wird gelöscht", "This will be deleted", "Будет удалено следующее"));
    if (A.GROSS.Bytes > 0) fj_s(x, "gt", groesse_von(fa, A.GROSS.Bytes, A.GROSS.Gekappt));
    cJSON *ga = cJSON_AddArrayToObject(x, "g");
    for (int g = 0; g < 8; g++) {
        if (!gn[g]) continue;
        qsort(gz[g], (size_t)gn[g], sizeof(b_zeile), b_vergleich);
        cJSON *y = cJSON_CreateObject(); fj_n(y, "k", KO[g]); fj_s(y, "n", gross11(kern_kat_name(KO[g]))); fj_n(y, "anz", gn[g]);
        cJSON *e = cJSON_AddArrayToObject(y, "e");
        for (int j = 0; j < gn[g] && j < 60; j++) {
            eintrag *f = gz[g][j].f; const char *nm, *ws; zeile_teilen(f, f->Kat, &nm, &ws);
            cJSON *z = cJSON_CreateObject(); fj_s(z, "n", nm); fj_s(z, "u", ws[0] ? VERB(fa, ws, " · ", schild_text(f, f->Kat)) : schild_text(f, f->Kat));
            if (kern_ampel(f) == AMPEL_ROT) fj_b(z, "rot", true);
            if (gz[g][j].da) fj_s(z, "g", groesse_von(fa, gz[g][j].b, gz[g][j].gek));
            const char *bid = bild_kennung(f); if (bid && strlen(bid) < 16) fj_s(z, "i", bid);
            fj_n(z, "k", f->Kat); cJSON_AddItemToArray(e, z);
        }
        cJSON_AddItemToArray(ga, y);
    }
    cJSON *bl = cJSON_AddArrayToObject(x, "bleibt");
    cJSON_AddItemToArray(bl, cJSON_CreateString(T3("Laufwerkskopplung", "Disc drive pairing", "Привязка дисковода"))); cJSON_AddItemToArray(bl, cJSON_CreateString(T3("Lizenzen und Konten", "Licenses and accounts", "Лицензии и учётные записи")));
    cJSON_AddItemToArray(bl, cJSON_CreateString(T3("Systemsoftware", "System software", "Системное ПО")));
    if (jb_da && !jb_gew) { const char *jn = kopf_jb_name(); cJSON_AddItemToArray(bl, cJSON_CreateString(jn && jn[0] ? VERB(fa, "Jailbreak ", jn) : "Jailbreak")); }
    cJSON_AddItemToArray(bl, cJSON_CreateString(T3("Alles nicht Angehakte", "Everything not ticked", "Всё неотмеченное")));
    fd_speicher_danach(x, weg);
    if (tippen_aktiv()) { fj_b(x, "tippen", true); fj_b(x, "tast", tastatur_offen); pthread_mutex_lock(&G.m); fj_s(x, "eingabe", G.eingabe); pthread_mutex_unlock(&G.m); fj_b(x, "passt", eingabe_passt()); }
}
/* Fertig (schirm_fertig): die Hinweise unter dem Ergebnis */
static void fd_fertig(cJSON *t)
{
    cJSON *x = cJSON_AddObjectToObject(t, "fertig");
    pthread_mutex_lock(&G.m); const char *kopf = a_kopie(fa, G.f_kopf ? G.f_kopf : ""), *sm = a_kopie(fa, G.f_sm ? G.f_sm : ""); pthread_mutex_unlock(&G.m);
    bool fehler = fertig_fehler();
    const char *wo = protokoll_wo(), *rt = kern_rest_text(K, fa);
    cJSON *h = cJSON_AddArrayToObject(x, "hw");
    #define HW(t_, c_, s_) do { cJSON *z_ = cJSON_CreateObject(); fj_s(z_, "t", t_); fj_s(z_, "c", c_); fj_s(z_, "s", s_); cJSON_AddItemToArray(h, z_); } while (0)
    HW(wo[0] ? VERB(fa, T3("Das Protokoll liegt ", "The log is ", "Журнал находится: "), wo, ".") : T3("Das Protokoll siehst du mit der Options-Taste.", "View the log with the Options button.", "Просмотрите журнал с помощью кнопки Options."), "d", "INFO");
    { const char *nl = strchr(kopf, '\n'); if (nl && nl[1]) HW(nl + 1, "d", "INFO"); }
    if (sm[0]) HW(sm, "y", "INFO");
    if (rt[0]) HW(rt, fehler ? "y" : "d", fehler ? "WARNUNG" : "INFO");
    #undef HW
    fj_b(x, "pflicht", neustart_pflicht);
    {   /* NEU 1.3: die TV-App zeichnet die Seite selbst - Überschrift und Ergebnis je Eintrag wie schirm_fertig (nicht Erledigte zuerst) */
        fj_b(x, "fehler", fehler); fj_b(x, "sim", K->simulation); fj_b(x, "deinst", auftrag_jetzt == AUF_DEINST);   /* NEU 1.4 */ fj_s(x, "gt", groesse_von(fa, A.rm_frei.Bytes, A.rm_frei.Gekappt));
        cJSON *e = cJSON_AddArrayToObject(x, "e"); int nf = 0, n = 0;
        pthread_mutex_lock(&erg_m);
        int *ix = erg_folge(fa);   /* NEU 1.4: nicht Erledigte zuerst, dann die größten */
        for (int q = 0; q < erg_n; q++) {
            int i = ix[q];
            if (erg[i].zustand >= 2) nf++;
            if (n++ >= 30) continue;
            cJSON *z = cJSON_CreateObject(); fj_s(z, "n", erg[i].name); fj_n(z, "k", erg[i].kat); fj_n(z, "z", erg[i].zustand);
            if (erg[i].hat_b) fj_s(z, "g", groesse_von(fa, erg[i].b, false));
            if (erg[i].grund[0]) fj_s(z, "gr", erg[i].grund);
            if (erg[i].bild[0]) fj_s(z, "i", erg[i].bild);   /* NEU 1.4 (PS5-Test 25.11.2026: in der App nur Buchstaben statt der Bilder) */
            cJSON_AddItemToArray(e, z);
        }
        fj_n(x, "en", erg_n); fj_n(x, "nf", nf);
        pthread_mutex_unlock(&erg_m);
    }
    fj_s(x, "wieder", VERB(fa, T3("PS5 neu starten und PS5 Cleanup noch einmal laufen lassen.", "Restart the PS5 and run PS5 Cleanup again.", "Перезапустите PS5 и снова запустите PS5 Cleanup."), wo[0] ? VERB(fa, T3(" Das Protokoll liegt ", " The log is ", " Журнал находится: "), wo, ".") : ""));
}
/* Auswahl: Reiter wie am Fernseher (sicht[]) und welcher gewählt ist */
static void fd_reiter(cJSON *t)
{
    sicht_neu();
    cJSON *a = cJSON_AddArrayToObject(t, "sicht");
    for (int i = 0; i < sicht_n; i++) cJSON_AddItemToArray(a, cJSON_CreateNumber(sicht[i]));
    fj_n(t, "ber", fokus_bereich);
    int k = sicht[fokus_bereich]; al_ordnen(k);
    fj_n(t, "mb", al_b); fj_n(t, "mt", al_mehr(al_b) ? al_t : -1);
    kasten_d d; memset(&d, 0, sizeof d); al_kasten_daten(520, k, &d);
    cJSON *x = cJSON_AddObjectToObject(t, "kasten");
    fj_s(x, "t", d.titel ? d.titel : ""); fj_s(x, "u", d.unter ? d.unter : ""); fj_n(x, "k", d.k);
    if (d.bild && d.bild != &RESTE_ZEILE) { const char *bid = bild_kennung(d.bild); if (bid && strlen(bid) < 16) fj_s(x, "i", bid); fj_b(x, "mitbild", true); }
    cJSON *ab = cJSON_AddArrayToObject(x, "abs");
    for (int i = 0; i < d.n; i++) {
        const k_absatz *q = &d.ab[i]; if (!q->text || !q->text[0]) continue;
        cJSON *z = cJSON_CreateObject();
        if (q->frage) fj_s(z, "f", gross11(q->frage));
        fj_s(z, "t", q->text);
        fj_s(z, "c", q->farbe == N_ROT ? "r" : q->farbe == N_GRUEN ? "g" : q->farbe == N_GELB || q->farbe == N_ORANGE ? "y" : q->farbe == N_GRAU || q->farbe == N_GRAU2 ? "d" : "t");
        if (q->sym) fj_s(z, "sym", q->sym == SYM_JAILBREAK ? "JAILBREAK" : q->sym == SYM_WARNUNG ? "WARNUNG" : q->sym == SYM_SCHLOSS ? "SCHLOSS" : "INFO");
        fj_n(z, "fc", (double)q->farbe);   /* NEU 1.3: genaue Farbe für die TV-App ("c" fasst Gelb und Orange zusammen) */
        cJSON_AddItemToArray(ab, z);
    }
    fj_n(x, "st_art", d.st_art); if (d.st) fj_s(x, "st", d.st);
    fj_s(t, "sort", sortierung == SORT_AZ ? "az" : "gr");
    fj_b(t, "ordner", ordner_zeigen);
}
/* NEU 1.3 (Hintergrundbetrieb): was die TV-App für "Einen Moment" (schirm_arbeit) und "Wird gelöscht" (schirm_loeschen) braucht */
static void fd_arbeit_tv(cJSON *t)
{
    cJSON *x = cJSON_AddObjectToObject(t, "ar");
    pthread_mutex_lock(&G.m);
    fj_s(x, "st", G.stand); fj_n(x, "p", G.prozent); fj_b(x, "unb", G.unbestimmt);
    cJSON *lg = cJSON_AddArrayToObject(x, "log");
    for (int i = G.log_n - 40 < 0 ? 0 : G.log_n - 40; i < G.log_n; i++) cJSON_AddItemToArray(lg, cJSON_CreateString(G.log[i]));
    pthread_mutex_unlock(&G.m);
    fj_n(x, "ms", arbeit_seit ? (double)(SDL_GetTicks() - arbeit_seit) : -1);
    fj_b(x, "suchen", auftrag_jetzt == AUF_SUCHEN || nach_loeschen); fj_b(x, "nl", nach_loeschen); fj_b(x, "ab", K->abbruch); fj_b(x, "abbr", A.abbrechbar);
}
static void fd_loeschen_tv(cJSON *t)
{
    cJSON *x = cJSON_AddObjectToObject(t, "lo");
    lz_nachfuehren();
    fj_n(x, "nr", lf_jetzt.nr); fj_n(x, "n", lf_jetzt.n); fj_b(x, "sim", K->simulation);
    { const char *sw = K->simulation ? NULL : sony_warte_text(); if (sw) fj_s(x, "w", sw); }   /* NEU 1.4: wartet auf Sony */
    cJSON *zl = cJSON_AddArrayToObject(x, "z");
    for (int i = 0; i < lz_n; i++) {
        cJSON *z = cJSON_CreateObject(); fj_s(z, "n", lz[i].name); fj_n(z, "z", lz[i].zustand); if (lz[i].hat_b) fj_s(z, "g", groesse_von(fa, lz[i].b, false));
        if (lz[i].haupt && lz[i].f) { fj_b(z, "h", true); fj_n(z, "k", lz[i].f->Kat); const char *bid = bild_kennung(lz[i].f); if (bid && strlen(bid) < 16) fj_s(z, "i", bid); }
        cJSON_AddItemToArray(zl, z);
    }
    fj_b(x, "anh", anhalten_gewuenscht && A.anhaltbar); fj_b(x, "anhalten", A.loescht && A.anhaltbar && !anhalten_gewuenscht);
}
static void fd_tv(cJSON *o)
{
    cJSON *t = cJSON_AddObjectToObject(o, "tv");
    bool dialog; const char *s = fd_schirm(&dialog);
    fj_s(t, "s", s); fj_b(t, "dialog", dialog); fj_s(o, "vnr", VERSION_NUMMER); fj_b(t, "opt", optionen_offen && !G.beschaeftigt && G.art == D_KEINER);
    fj_b(t, "prot", protokoll_offen); fj_n(t, "df", dlg_fokus); fj_b(t, "upd_offen", UPD.offen && optionen_offen);
    fj_n(t, "psc", prot_scroll);   /* NEU 1.3: TV-App - Bildlauf der Protokoll-Ansicht */
    if (fern_info_offen && fern_an()) {   /* NEU 1.3: TV-App - Tafel "Bedienung im Browser" (schirm_fern_info) */
        char a[64]; fern_adresse(a, sizeof a); char st[300]; int sk = fern_kontakt(st, sizeof st);
        cJSON *fi = cJSON_AddObjectToObject(t, "fi"); fj_s(fi, "a", a); fj_s(fi, "st", st); fj_n(fi, "sk", sk);
    }
    fj_b(t, "besch", G.beschaeftigt); fj_n(t, "dsc", dlg_scroll); fj_b(t, "such", auftrag_jetzt == AUF_SUCHEN);   /* NEU 1.3: TV-App (kein ○-Balken, solange gearbeitet wird) */
    /* NEU 1.3 (Hintergrundbetrieb): Halten, wie es der Hintergrund zählt - die TV-App zeichnet daraus Kreis und Balken (0 bis 1000) */
    if (kreis_seit) { Uint32 m = SDL_GetTicks() - kreis_seit; fj_n(t, "kh", m > 1000 ? 1000 : m); }
    if (x_seit) { Uint32 m = SDL_GetTicks() - x_seit; fj_n(t, "xh", m >= HALTEN_MS ? 1000 : m * 1000 / HALTEN_MS); }
    if (!strcmp(s, "start") || !strcmp(s, "suche") || !strcmp(s, "nachher")) fd_chips(t);
    if (!strcmp(s, "suche")) { fd_suche(t); fd_wusstest(t, 0); }
    if (!strcmp(s, "loeschen")) fd_wusstest(t, 1);
    if (!strcmp(s, "nachher")) fd_nachher(t);
    if (!strcmp(s, "liste")) fd_reiter(t);
    if (optionen_offen) fd_optionen(t);
    if (UPD.offen) fd_update(t);
    if (RM.offen) fd_rm(t);
    if (!strcmp(s, "komplett")) fd_komplett(t);
    if (!strcmp(s, "best")) fd_best(t);
    if (!strcmp(s, "fertig")) fd_fertig(t);
    if (protokoll_offen) {   /* wo das Protokoll liegt und der Kasten "Rückmeldung (freiwillig)" - wie schirm_protokoll */
        pthread_mutex_lock(&G.m);
        const char *wo = prot_stick_f ? VERB(fa, T3("Gespeichert auf dem USB-Laufwerk: ", "Saved on the USB drive: ", "Сохранено на USB-накопителе: "), prot_stick_pfad)
                       : prot_f ? VERB(fa, T3("Gespeichert auf der PS5: ", "Saved on the PS5: ", "Сохранено на PS5: "), prot_intern_pfad, T3("  ·  □ = zusätzlich auf das USB-Laufwerk", "  ·  □ = also save to the USB drive", "  ·  □ = также сохранить на USB"))
#ifdef KERN_LOESCHEN
                       : T3("Nur hier in der Ansicht  ·  □ = auf das USB-Laufwerk speichern", "Only in this view  ·  □ = save to the USB drive", "Только на этом экране  ·  □ = сохранить на USB");
#else
                       : T3("Nur hier in der Ansicht – die Testfassung speichert nichts", "Only in this view – the test version saves nothing", "Только на этом экране — тестовая версия ничего не сохраняет");
#endif
        pthread_mutex_unlock(&G.m);
        fj_s(t, "prot_wo", prot_meldung[0] ? prot_meldung : wo); fj_b(t, "prot_gelb", prot_meldung[0] != 0);
#ifdef KERN_LOESCHEN
        fj_b(t, "prot_usb", true);
#endif
        rueckmeldung r = rueckmeldung_daten(); int qn = rueckmeldung_qr(&r);
        if (qn > 0) {
            cJSON *k = cJSON_AddObjectToObject(t, "prot_rm");
            char *q = a_hole(fa, (size_t)qn * (size_t)(qn + 1) + 1); size_t p = 0;
            for (int j = 0; j < qn; j++) { for (int i = 0; i < qn; i++) q[p++] = qrcodegen_getModule(qr_bild, i, j) ? '1' : '0'; q[p++] = j + 1 < qn ? '/' : 0; }
            fj_s(k, "qr", q);
            fj_s(k, "info", VERB(fa, T3("Mit dem Handy scannen und sagen, ob es geklappt hat.\nIm Code: ", "Scan with your phone and tell us whether it worked.\nIn the code: ", "Отсканируйте телефоном и сообщите, всё ли получилось.\nВ коде: "),
                                 rueckmeldung_werte(fa, &r), T3(" – dazu Jailbreak-Einstieg, Speicher, ShadowMount, Zahlen je Bereich", " – plus jailbreak entry, storage, ShadowMount, numbers per area", " — также способ запуска джейлбрейка, хранилище, ShadowMount и показатели по разделам"),
                                 r.fe_n ? T3(" und Fehlercodes", " and error codes", " и коды ошибок") : "", T3(". Das Handy zeigt alles vor dem Senden.", ". Your phone shows everything before sending.", ". Перед отправкой все данные будут показаны на телефоне.")));
            fj_s(k, "schutz", T3("Keine Namen von Spielen oder Apps, kein Konto, keine Dateien. Gesendet wird erst mit \"Senden\" am Handy.", "No game or app names, no account, no files. Nothing is sent until you tap \"Send\" on your phone.", "Без названий игр и приложений, учётных записей и файлов. Данные отправляются только после нажатия «Отправить» на телефоне."));
            const char *adr = RUECKMELDUNG_ADRESSE; if (!strncmp(adr, "https://", 8)) adr += 8;
            fj_s(k, "adr", VERB(fa, T3("Ohne Scannen: ", "Without scanning: ", "Без сканирования: "), adr));
            fj_s(k, "link", rueckmeldung_link(fa, &r));
        }
    }
    if (!strcmp(s, "arbeit")) fd_arbeit_tv(t);
    if (!strcmp(s, "loeschen")) fd_loeschen_tv(t);
    if (!strcmp(s, "loeschen")) { pthread_mutex_lock(&G.m); fj_b(t, "unb", G.unbestimmt); fj_n(t, "p", G.prozent); pthread_mutex_unlock(&G.m); }
}
