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
    return 0;
}
