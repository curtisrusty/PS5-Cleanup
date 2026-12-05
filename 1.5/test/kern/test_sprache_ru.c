#include "../../kern/basis.h"
#include <assert.h>
#include <string.h>
int main(void)
{
    for (int i = 0; i < SP_ANZAHL; ++i) { sp_setzen(i); assert(sp_aus_kuerzel(sp_kuerzel()) == i); }
    sp_setzen(SP_RU);
    assert(!strcmp(sp_name(SP_RU), "Русский"));
    assert(sp_aus_kuerzel("ru-RU") == SP_RU);
    assert(!strcmp(T("Sprache: Deutsch", "Language: English"), "Язык: Русский"));
    assert(!strcmp(T("de", "untranslated test key"), "untranslated test key"));
    /* Cyrillic case folding and UTF-8 decoding, including truncated input. */
    assert(txt_gleich_ci("Привет, Ёж!", "ПРИВЕТ, ёЖ!"));
    assert(!txt_gleich_ci("е", "ё"));
    assert(txt_gleich_ci("Grüße", "GRüßE"));
    const unsigned char *p = (const unsigned char *)"Яё";
    assert(utf8_naechstes(&p) == 0x42F);
    assert(utf8_naechstes(&p) == 0x451);
    assert(*p == 0);
    const unsigned char truncated[] = {0xD0, 0};
    p = truncated;
    assert(utf8_naechstes(&p) == 0xFFFD && *p == 0);
    char buf[32];
    utf8_kopie(buf, sizeof buf, "Привет");
    assert(!strcmp(buf, "Привет"));
    utf8_kopie(buf, 7, "Привет");
    assert(!strcmp(buf, "П…"));
    utf8_kopie(buf, 8, "Привет");
    assert(!strcmp(buf, "Пр…"));
    utf8_kopie(buf, 4, "Привет");
    assert(!strcmp(buf, "…"));
    utf8_kopie(buf, 3, "Привет");
    assert(!strcmp(buf, ""));
    utf8_kopie(buf, 1, "Привет");
    assert(!strcmp(buf, ""));
    buf[0] = 'X';
    utf8_kopie(buf, 0, "Привет");
    assert(buf[0] == 'X');
    utf8_kopie(buf, 5, "😀abc");
    assert(!strcmp(buf, "…"));
    /* Raw copies must not introduce an ellipsis in any language. */
    const int langs[] = {SP_DE, SP_ENG, SP_ES, SP_PT, SP_RU};
    for (unsigned i = 0; i < sizeof langs / sizeof langs[0]; ++i) {
        sp_setzen(langs[i]);
        utf8_kopie_roh(buf, sizeof buf, "Привет");
        assert(!strcmp(buf, "Привет"));
        utf8_kopie_roh(buf, 6, "Привет");
        assert(!strcmp(buf, "Пр"));
        utf8_kopie_roh(buf, 5, "😀abc");
        assert(!strcmp(buf, "😀"));
        utf8_kopie_roh(buf, 4, "😀abc");
        assert(!strcmp(buf, ""));
        utf8_kopie_roh(buf, 4, "abcdef");
        assert(!strcmp(buf, "abc"));
        utf8_kopie_roh(buf, 1, "abc");
        assert(!strcmp(buf, ""));
        buf[0] = 'X';
        utf8_kopie_roh(buf, 0, "abc");
        assert(buf[0] == 'X');
    }
    return 0;
}
