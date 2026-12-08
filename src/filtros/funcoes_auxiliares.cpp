#include"funcoes_auxiliares.hpp"
#include<cmath>
#include<cstdint>


//função de clipping
int16_t clipping (double valor) {
    if (std::isnan(valor))
        return 0;   // NaN nao pode virar int16_t (comportamento indefinido)
    if (valor > 32767.0)
        return 32767;
    if (valor < -32768.0)
        return -32768;

    return static_cast<int16_t>(valor); //retorna o valor float convertido para binário
}
