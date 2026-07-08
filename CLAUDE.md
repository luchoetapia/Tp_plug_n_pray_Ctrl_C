# Contexto del TP: Sistemas Operativos (UTN-FRBA)

## 1. El Proyecto y Entorno
* **Objetivo:** Implementar un sistema distribuido que simula un Sistema Operativo modular.
* **Lenguaje:** C (Estándar C99 / POSIX Threads).
* **Entorno:** Linux (Ubuntu), arquitectura de 32/64 bits.
* **Librería de la Cátedra:** `so-commons-library` (`<commons/collections/list.h>`, `queue.h`, `dictionary.h`, `<commons/config.h>`, `<commons/log.h>`, `<commons/string.h>`).

---

# Reglas de Interacción (Ahorro Estricto de Tokens)

Para maximizar la eficiencia y reducir el consumo de tokens en este chat, debés cumplir las siguientes directivas:

1. **Respuestas Directas:** Prohibidos los saludos, introducciones, disculpas o cierres de cortesía. Ve directo al grano o al bloque de código.
3. **Código Compacto y Diferencial:** No reescribas archivos completos. Mostrá únicamente la función afectada o las líneas modificadas, utilizando comentarios (`// ...`) para denotar código omitido.
4. **Explicaciones Minimalistas:** No expliques qué hace una función estándar de C o de las commons a menos que te lo pida. Enfocá las explicaciones solo en la lógica de sincronización (evitar deadlocks/race conditions) o algoritmos de planificación.
5. **Estilo del Código:** Respetar las convenciones típicas del TP (estructuras que devuelven punteros, nombres descriptivos, liberación de memoria con destructores de las commons si aplica).
