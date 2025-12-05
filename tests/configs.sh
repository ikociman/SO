#!/bin/bash

# Verificar si sshpass está instalado
if ! command -v sshpass &> /dev/null; then
    echo "Error: sshpass no está instalado."
    echo "Instálalo con: sudo apt install sshpass"
    exit 1
fi

# Menú de selección
echo ""
echo "=== SELECCIONA UNA CONFIGURACIÓN ==="
echo "  1) Prueba Planificación : FIFO"
echo "  2) Prueba Planificación : AGING"
echo ""
read -p "Ingresa el número de opción: " opcion
echo ""
source servidores.conf

if [ "$opcion" -eq 1 ]; then
    echo "Opción 1 - FIFO [Test 1]"
    echo ""
    echo "=== MASTER ==="
    sshpass -p "$CONTRASENA" ssh -o StrictHostKeyChecking=no -o LogLevel=ERROR "${USUARIO}@${IP_MASTER}" 'bash -s' << EOF
cd ${RUTA_BASE}/master
echo -e "PUERTO_ESCUCHA=9001\nALGORITMO_PLANIFICACION=FIFO\nTIEMPO_AGING=500\nLOG_LEVEL=INFO\nLOG_FILE=master.log\nLOG_CONSOLE=1\nSHOW_ERRORS=0" > master.config
cat master.config
EOF

    echo ""
    echo "=== WORKER ==="
    sshpass -p "$CONTRASENA" ssh -o StrictHostKeyChecking=no -o LogLevel=ERROR "${USUARIO}@${IP_WORKER}" 'bash -s' << EOF
cd ${RUTA_BASE}/worker
echo -e "IP_MASTER=${IP_MASTER}\nPUERTO_MASTER=9001\nIP_STORAGE=${IP_STORAGE}\nPUERTO_STORAGE=9002\nTAM_MEMORIA=1024\nRETARDO_MEMORIA=50\nALGORITMO_REEMPLAZO=LRU\nPATH_QUERIES=/home/utnso/query_control/queries\nPATH_SCRIPTS=../query_control/queries\nLOG_LEVEL=DEBUG" > worker1.config
echo -e "IP_MASTER=${IP_MASTER}\nPUERTO_MASTER=9001\nIP_STORAGE=${IP_STORAGE}\nPUERTO_STORAGE=9002\nTAM_MEMORIA=1024\nRETARDO_MEMORIA=50\nALGORITMO_REEMPLAZO=CLOCK-M\nPATH_QUERIES=/home/utnso/query_control/queries\nPATH_SCRIPTS=../query_control/queries\nLOG_LEVEL=DEBUG" > worker2.config
echo "--- worker1.config ---"
cat worker1.config
echo ""
echo "--- worker2.config ---"
cat worker2.config
EOF

    echo ""
    echo "=== STORAGE ==="
    sshpass -p "$CONTRASENA" ssh -o StrictHostKeyChecking=no -o LogLevel=ERROR "${USUARIO}@${IP_STORAGE}" 'bash -s' << EOF
cd ${RUTA_BASE}/storage
echo -e "PUERTO_ESCUCHA=9002\nFRESH_START=TRUE\nPUNTO_MONTAJE=/home/utnso/storage\nRETARDO_OPERACION=25\nRETARDO_ACCESO_BLOQUE=25\nLOG_LEVEL=DEBUG" > storage.config
echo -e "FS_SIZE=65536\nBLOCK_SIZE=16" > superblock.config
echo "--- storage.config ---"
cat storage.config
echo ""
echo "--- superblock.config ---"
cat superblock.config
EOF

    echo ""
    echo "=== QUERY_CONTROL ==="
    sshpass -p "$CONTRASENA" ssh -o StrictHostKeyChecking=no -o LogLevel=ERROR "${USUARIO}@${IP_QUERY_CONTROL}" 'bash -s' << EOF
cd ${RUTA_BASE}/query_control
echo -e "IP_MASTER=${IP_MASTER}\nPUERTO_MASTER=9001\nLOG_LEVEL=INFO" > query_control.config
cat query_control.config
EOF

    echo ""
    echo "########################################################"
    echo "#           Prueba Planificación : FIFO                #"
    echo "########################################################"
    echo ""
    echo "============================  1  ============================"
    echo "./bin/storage storage.config"
    echo ""
    echo "============================  2  ============================"
    echo "./bin/master master.config"
    echo ""
    echo "============================  3  ============================"
    echo "./bin/worker worker1.config 1"
    echo "./bin/worker worker2.config 2"
    echo ""
    echo "============================  4  ============================"
    echo "./bin/query_control query_control.config FIFO_1 4"
    echo "./bin/query_control query_control.config FIFO_2 3"
    echo "./bin/query_control query_control.config FIFO_3 5"
    echo "./bin/query_control query_control.config FIFO_4 1"
    echo ""
    echo "============================  5  ============================"
    echo "Cuando termina de ejecutar cancalar todos los modulos y seguir con el 2 de AGING"
    echo ""

elif [ "$opcion" -eq 2 ]; then
    echo "Opción 2 - AGING [Test 2]"
    
    echo "=== MASTER ==="
    sshpass -p "$CONTRASENA" ssh -o StrictHostKeyChecking=no -o LogLevel=ERROR "${USUARIO}@${IP_MASTER}" 'bash -s' << EOF
cd ${RUTA_BASE}/master
echo -e "PUERTO_ESCUCHA=9001\nALGORITMO_PLANIFICACION=PRIORIDADES\nTIEMPO_AGING=500\nLOG_LEVEL=INFO\nLOG_FILE=master.log\nLOG_CONSOLE=1\nSHOW_ERRORS=0" > master.config
cat master.config
EOF

    echo ""
    echo "=== STORAGE ==="
    sshpass -p "$CONTRASENA" ssh -o StrictHostKeyChecking=no -o LogLevel=ERROR "${USUARIO}@${IP_STORAGE}" 'bash -s' << EOF
cd ${RUTA_BASE}/storage
echo -e "PUERTO_ESCUCHA=9002\nFRESH_START=FALSE\nPUNTO_MONTAJE=/home/utnso/storage\nRETARDO_OPERACION=25\nRETARDO_ACCESO_BLOQUE=25\nLOG_LEVEL=DEBUG" > storage.config
echo "--- storage.config ---"
cat storage.config
EOF

    echo ""
    echo "########################################################"
    echo "#           Prueba Planificación : AGING               #"
    echo "########################################################"
    echo ""
    echo "============================  1  ============================"
    echo "./bin/storage storage.config"
    echo ""
    echo "============================  2  ============================"
    echo "./bin/master master.config"
    echo ""
    echo "============================  3  ============================"
    echo "./bin/worker worker1.config 1"
    echo "./bin/worker worker2.config 2"
    echo ""
    echo "============================  4  ============================"
    echo "./bin/query_control query_control.config AGING_1 4"
    echo "./bin/query_control query_control.config AGING_2 3"
    echo "./bin/query_control query_control.config AGING_3 5"
    echo "./bin/query_control query_control.config AGING_4 1"
    echo ""
    echo "============================  5  ============================"
    echo "Cuando termina de ejecutar cancalar todos los modulos y seguir con el 3"
    echo ""

else
    echo "Opción inválida"
    exit 1
fi

echo ""
echo "=== Finalizado ==="
echo ""