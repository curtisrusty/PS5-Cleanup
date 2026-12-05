#include "../../kern/basis.h"
#include <assert.h>
#include <string.h>
int main(void)
{
    sprache_setzen(LANG_DE);
    assert(sprache_aktuell() == LANG_DE && !strcmp(T3("de", "en", "ru"), "de"));
    sprache_setzen(LANG_EN);
    assert(sprache_aktuell() == LANG_EN && !strcmp(T3("de", "en", "ru"), "en"));
    sprache_setzen(LANG_RU);
    assert(sprache_aktuell() == LANG_RU && !strcmp(T3("de", "en", "ru"), "ru"));
    assert(!strcmp(T("de", "en"), "en"));
    assert(!strcmp(T3("de", "en", NULL), "en"));
    sprache_setzen(LANG_DE);
    assert(!SP_RU && !SP_EN);
    SP_EN = true;
    assert(sprache_aktuell() == LANG_EN);
    const int counts[] = {0, 1, 2, 4, 5, 11, 12, 14, 21, 22, 25, 101, 111, -21, -14};
    const char *expected[] = {"many", "one", "few", "few", "many", "many", "many", "many", "one", "few", "many", "one", "many", "one", "many"};
    for (unsigned i = 0; i < sizeof(counts)/sizeof(counts[0]); ++i)
        assert(!strcmp(ru_plural(counts[i], "one", "few", "many"), expected[i]));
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
    const sprache_t langs[] = {LANG_DE, LANG_EN, LANG_RU};
    for (unsigned i = 0; i < sizeof langs / sizeof langs[0]; ++i) {
        sprache_setzen(langs[i]);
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
