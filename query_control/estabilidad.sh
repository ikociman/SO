
#!/bin/bash

# Configuración
CONFIG="query_control.config"
INSTANCIAS=25
PRIORIDAD=20

# Nombres de las queries
declare -a NOMBRES=("AGING_1" "AGING_2" "AGING_3" "AGING_4")

echo "Ejecutando $INSTANCIAS instancias de cada query AGING con prioridad $PRIORIDAD"

# Por cada query AGING, lanza 25 instancias
for nombre in "${NOMBRES[@]}"; do
    echo "---------------------------------------------"
    echo "Lanzando $INSTANCIAS instancias de $nombre"
    echo "---------------------------------------------"

    for ((i = 1; i <= INSTANCIAS; i++)); do
        ./bin/query_control "$CONFIG" "$nombre" "$PRIORIDAD" &
    done
done

echo "---------------------------------------------"
echo "Total: $((INSTANCIAS * ${#NOMBRES[@]})) procesos lanzados en segundo plano"