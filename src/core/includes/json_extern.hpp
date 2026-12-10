#pragma once

// Подключаем сам заголовок nlohmann/json, а затем запрещаем его
// неявное инстанцирование в коде программы: нужные символы будут
// взяты из статической библиотеки dist/libjson.a.
#include "../../includes/json.hpp"

extern template class nlohmann::basic_json<>;
