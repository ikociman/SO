#!/bin/bash

# Configuración
RETARDO_OPERACION=25
RETARDO_ACCESO_BLOQUE=25
FRESH_START="TRUE"

FS_SIZE=65536
BLOCK_SIZE=16

# Actualizar worker1.config
sed -i "s/^RETARDO_OPERACION=.*/RETARDO_OPERACION=$RETARDO_OPERACION/" storage.config
sed -i "s/^RETARDO_ACCESO_BLOQUE=.*/RETARDO_ACCESO_BLOQUE=$RETARDO_ACCESO_BLOQUE/" storage.config
sed -i "s/^FRESH_START=.*/FRESH_START=$FRESH_START/" storage.config

echo "Configuración Storage actualizada :"
cat storage.config
echo " "
echo " "

sed -i "s/^FS_SIZE=.*/FS_SIZE=$FS_SIZE/" superblock.config
sed -i "s/^BLOCK_SIZE=.*/BLOCK_SIZE=$BLOCK_SIZE/" superblock.config

echo "Configuración Superblock actualizada :"
cat superblock.config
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

echo "Configuracion lista para test 1, iniciar storage :"
echo ""
echo "./bin/storage storage.config"
echo ""
echo ""