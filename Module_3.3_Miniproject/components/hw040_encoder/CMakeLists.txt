idf_component_register(
    # Список файлів з кодом (.c, .cpp)    
    SRCS "hw040_encoder.c"
    # Папка з .h файлами, доступними іншим компонентам
    INCLUDE_DIRS "include"
    #вказує компоненти, які потрібні лише всередині .c/.cpp файлів (допомагає уникнути циклічних залежностей і прискорює компіляцію).
    PRIV_REQUIRES esp_driver_pcnt esp_driver_gpio
)