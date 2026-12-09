// Компилируемая часть header-only библиотеки nlohmann/json.
//
// Здесь мы явно инстанцируем basic_json<>, чтобы все его нешаблонные
// методы попали в объектный файл, из которого затем собирается
// статическая библиотека dist/libjson.a.
#include "includes/json.hpp"

template class nlohmann::basic_json<>;
