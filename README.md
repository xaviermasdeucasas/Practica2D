# Práctica 2D - Reloj y Contador de Pulsos Web con ESP32

## Objetivo
Desarrollar un sistema embebido que combine interrupciones de hardware con conectividad WiFi. El ESP32 crea un servidor web que muestra un reloj en tiempo real y un contador de pulsaciones registradas por un botón físico.

## Funcionamiento del Código
* **Modo Access Point:** El ESP32 despliega su propia red WiFi (`ESP32_Reloj`) para que cualquier dispositivo se conecte sin necesidad de un router externo.
* **Interrupciones (ISR):** El conteo de los pulsos del botón se realiza mediante una interrupción de hardware configurada en flanco de bajada (`FALLING`), garantizando que no se pierda ningún evento. Se incluye un filtro anti-rebotes (`debounce`) por software basado en `millis()`.
* **Reloj en Tiempo Real:** En el bucle principal (`loop`), el sistema calcula las horas, minutos y segundos transcurridos desde el arranque del microcontrolador utilizando aritmética modular.
* **Server-Sent Events (SSE):** Para evitar recargar la página web constantemente, el ESP32 envía los datos (el tiempo del reloj y los pulsos) empaquetados en un archivo JSON cada 1 segundo. El cliente JavaScript (en el navegador) los desempaqueta y actualiza el DOM de forma asíncrona.