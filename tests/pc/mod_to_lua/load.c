/* Whether the port's Lua loads each script of its standard input, a line with its size before it: "ok", or what it says (test_mod_to_lua.py). */
#include "pc/third_party/lua/lauxlib.h"
#include "pc/third_party/lua/lua.h"
#include <stdio.h>
#include <stdlib.h>
int main(void)
{
    unsigned long size;
    while (scanf("%lu", &size) == 1 && getchar() == '\n') {
        lua_State *L = luaL_newstate();
        char *text = malloc(size + 1);
        if (!text || fread(text, 1, size, stdin) != size) return 1;
        puts(luaL_loadbuffer(L, text, size, "=script") ? lua_tostring(L, -1) : "ok");
        lua_close(L);
        free(text);
    }
    return 0;
}
