#include <iostream>
#include <string>
#include <windows.h>
#include "criptografia1.cpp"
int main() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    CriptografiaUm criptografia;
    criptografia.crip();
    return 0;
}