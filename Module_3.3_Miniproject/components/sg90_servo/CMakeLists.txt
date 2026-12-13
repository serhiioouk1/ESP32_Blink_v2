idf_component_register(
    # Список файлів з кодом (.c, .cpp)
    SRCS "sg90_servo.c"
    # Папка з .h файлами, доступними іншим компонентам
    INCLUDE_DIRS "include"
    # Інші компоненти, які потрібні цьому модулю
    REQUIRES esp_driver_gpio
    #вказує компоненти, які потрібні лише всередині .c/.cpp файлів (допомагає уникнути циклічних залежностей і прискорює компіляцію).
    PRIV_REQUIRES esp_driver_ledc
)