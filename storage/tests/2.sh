#!/bin/bash

# Configuración
FRESH_START="FALSE"

# Actualizar worker1.config
sed -i "s/^FRESH_START=.*/FRESH_START=$FRESH_START/" storage.config

echo "Configuración Storage actualizada :"
cat storage.config
echo " "
echo " "


#echo "Ejecutando Storage ..."
#echo " "
#echo " "

# Ejecutar los 4 Query Controls en paralelo
#stdbuf -oL ./bin/storage storage.config 2>&1 | sed 's/^/[S1] /'

#wait
#echo ""
#echo "Todas los storage finalizados"

echo "Configuracion lista para test 2, iniciar storage :"
echo ""
echo "./bin/storage storage.config"
echo ""
echo ""