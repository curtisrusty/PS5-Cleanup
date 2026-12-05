#include "../../kern/kern.h"
#include <assert.h>
#include <string.h>
#include <locale.h>
int main(void) {
    setlocale(LC_NUMERIC, "C");
    arena *a = arena_neu();
    sprache_setzen(LANG_RU);
    assert(!strcmp(kern_zahl_n0(a, 12345), "12 345"));
    assert(!strcmp(kern_groesse_text(a, 512), "512 Б"));
    assert(!strcmp(kern_groesse_text(a, 131072), "128 КБ"));
    assert(!strcmp(kern_groesse_text(a, 1572864), "1,5 МБ"));
    assert(!strcmp(kern_groesse_text(a, 1610612736), "1,5 ГБ"));
    assert(!strcmp(kern_groesse_text(a, 2199023255552LL), "2,00 ТБ"));
    sprache_setzen(LANG_EN);
    assert(!strcmp(kern_zahl_n0(a, 12345), "12,345"));
    assert(!strcmp(kern_groesse_text(a, 1572864), "1.5 MB"));
    sprache_setzen(LANG_DE);
    assert(!strcmp(kern_zahl_n0(a, 12345), "12.345"));
    assert(!strcmp(kern_groesse_text(a, 1572864), "1,5 MB"));
    arena_frei(a);
    return 0;
}
