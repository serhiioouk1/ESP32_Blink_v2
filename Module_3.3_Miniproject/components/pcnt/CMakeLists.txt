idf_component_register(
    SRCS "hw040_encoder.c"                  # Список файлів з кодом (.c, .cpp)
    INCLUDE_DIRS "include"              # Папка з .h файлами, доступними іншим компонентам
    # Інші компоненти, які потрібні цьому модулю
    REQUIRES esp_driver_pcnt esp_driver_gpio
    # PRIV_REQUIRES #вказує компоненти, які потрібні лише всередині .c/.cpp файлів (допомагає уникнути циклічних залежностей і прискорює компіляцію).
)