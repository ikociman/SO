#!/bin/bash

# Configuración
ALGORITMO="FIFO"
TIEMPO_AGING=500

# Actualizar master.config
sed -i "s/^ALGORITMO_PLANIFICACION=.*/ALGORITMO_PLANIFICACION=$ALGORITMO/" master.config
sed -i "s/^TIEMPO_AGING=.*/TIEMPO_AGING=$TIEMPO_AGING/" master.config
echo ""
echo "Configuración actualizada:"
cat master.config
echo ""
#echo "Ejecutando Master..."
echo ""

# Ejecutar los 4 Query Controls en paralelo
#stdbuf -oL ./bin/master master.config 2>&1 | stdbuf -oL sed 's/^/[M1] /'

#wait
#echo ""

#echo "Todas las queries finalizaron"

echo "Configuracion lista para test 1, iniciar master :"
echo ""
echo "./bin/master master.config"
echo ""
echo ""