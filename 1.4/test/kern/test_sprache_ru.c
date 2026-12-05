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
    return 0;
}
