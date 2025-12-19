# UNCOMPLETE
## Lrgen
Esto es un generador de estados LR(1) optimizado.

### 1. Entrada
  - Símbolos terminales
  - Símbolos no terminales
  - Reglas

Es necesario insertar todos los símbolos de la gramática al principio. Deben
estár en orden, primero todos los terminales y después los no terminales. Se
validará cada símbolo: solo pueden aparecer letras, nada de caracteres
especiales; los terminales en minúsculas y los no terminales en mayúsculas.

Una vez insertados y validados todos los símbolos se insertan las reglas. Una
regla solo puede tener un no terminal como LHS. Cada símbolo de cada regla se
valida respecto a los símbolos previamente introducidos.

A medida que se van agregando reglas, se determina si un LHS es nullable de
manera inmediata o no. También se van registrando las dependencias de cada
símbolo. Dicho de otra manera, ¿En qué reglas aparece cierto símbolo en su RHS?
Estos datos se usarán después para completar la lista de símbolos nullable.

### 2. Calcular datos auxiliares
  - nullable
  - FIRST

Se utiliza un algoritmo de punto fijo y la lista de dependencias para completar
la lista de símbolos nullable. Una vez completada se puede utilizar para
generar una lista FIRST.

3. Cerrar estados
