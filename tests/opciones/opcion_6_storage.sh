echo "Opción 6 - Prueba Storage : STORAGE_1, STORAGE_2, STORAGE_3, STORAGE_4 [Test 6]"
echo ""
echo "=== MASTER ==="
sshpass -p "$CONTRASENA" ssh -o StrictHostKeyChecking=no -o LogLevel=ERROR "${USUARIO}@${IP_MASTER}" 'bash -s' << EOF
cd ${RUTA_BASE}/master
echo -e "PUERTO_ESCUCHA=9001\nALGORITMO_PLANIFICACION=PRIORIDADES\nTIEMPO_AGING=0\nLOG_LEVEL=INFO\nLOG_FILE=master.log\nLOG_CONSOLE=1\nSHOW_ERRORS=0" > master.config
cat master.config
EOF

echo ""
echo "=== WORKER ==="
sshpass -p "$CONTRASENA" ssh -o StrictHostKeyChecking=no -o LogLevel=ERROR "${USUARIO}@${IP_WORKER}" 'bash -s' << EOF
cd ${RUTA_BASE}/worker
echo -e "IP_MASTER=${IP_MASTER}\nPUERTO_MASTER=9001\nIP_STORAGE=${IP_STORAGE}\nPUERTO_STORAGE=9002\nTAM_MEMORIA=128\nRETARDO_MEMORIA=25\nALGORITMO_REEMPLAZO=LRU\nPATH_QUERIES=/home/utnso/query_control/queries\nPATH_SCRIPTS=../query_control/queries\nLOG_LEVEL=DEBUG" > worker.config
echo "--- worker.config ---"
cat worker.config
EOF

echo ""
echo "=== STORAGE ==="
sshpass -p "$CONTRASENA" ssh -o StrictHostKeyChecking=no -o LogLevel=ERROR "${USUARIO}@${IP_STORAGE}" 'bash -s' << EOF
cd ${RUTA_BASE}/storage
echo -e "PUERTO_ESCUCHA=9002\nFRESH_START=FALSE\nPUNTO_MONTAJE=/home/utnso/storage\nRETARDO_OPERACION=50\nRETARDO_ACCESO_BLOQUE=50\nLOG_LEVEL=DEBUG" > storage.config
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
echo "###############################################################"
echo "# Prueba Storage : STORAGE_1, STORAGE_2, STORAGE_3, STORAGE_4 #"
echo "###############################################################"
echo ""
echo "============================  1  ============================"
echo "./bin/storage storage.config"
echo ""
echo "============================  2  ============================"
echo "./bin/master master.config"
echo ""
echo "============================  3  ============================"
echo "./bin/worker worker.config 1"
echo ""
echo "============================  4  ============================"
echo "./bin/query_control query_control.config STORAGE_1 0"
echo "./bin/query_control query_control.config STORAGE_2 2"
echo "./bin/query_control query_control.config STORAGE_3 4"
echo "./bin/query_control query_control.config STORAGE_4 6"
echo ""
echo "============================  5  ============================"
echo "Cuando termina de ejecutar cancalar todos los modulos y seguir con el 7 de STORAGE_5"
echo ""
