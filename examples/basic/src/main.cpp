import std;
import zhefeng7110.mwrap.mpaland_printf;

extern "C" void _putchar(char character) {
    std::putchar(character);
}

int main() {
    char buf[64]{};
    mpaland::snprintf(buf, sizeof(buf), "Hello %s %s!", "mpaland/printf", "4.2.2");
    mpaland::printf("%s\n", buf);
    return 0;
}
