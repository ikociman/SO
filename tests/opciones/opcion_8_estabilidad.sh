echo "Opción 8 - ESTABILIDAD [Test 8]"
echo ""
echo "=== MASTER ==="
sshpass -p "$CONTRASENA" ssh -o StrictHostKeyChecking=no -o LogLevel=ERROR "${USUARIO}@${IP_MASTER}" 'bash -s' << EOF
cd ${RUTA_BASE}/master
echo -e "PUERTO_ESCUCHA=9001\nALGORITMO_PLANIFICACION=PRIORIDADES\nTIEMPO_AGING=25\nLOG_LEVEL=INFO\nLOG_FILE=master.log\nLOG_CONSOLE=1\nSHOW_ERRORS=0" > master.config
cat master.config
EOF

echo ""
echo "=== WORKER ==="
sshpass -p "$CONTRASENA" ssh -o StrictHostKeyChecking=no -o LogLevel=ERROR "${USUARIO}@${IP_WORKER}" 'bash -s' << EOF
cd ${RUTA_BASE}/worker
echo -e "IP_MASTER=${IP_MASTER}\nPUERTO_MASTER=9001\nIP_STORAGE=${IP_STORAGE}\nPUERTO_STORAGE=9002\nTAM_MEMORIA=128\nRETARDO_MEMORIA=10\nALGORITMO_REEMPLAZO=LRU\nPATH_QUERIES=/home/utnso/query_control/queries\nPATH_SCRIPTS=../query_control/queries\nLOG_LEVEL=DEBUG" > worker1.config
echo -e "IP_MASTER=${IP_MASTER}\nPUERTO_MASTER=9001\nIP_STORAGE=${IP_STORAGE}\nPUERTO_STORAGE=9002\nTAM_MEMORIA=256\nRETARDO_MEMORIA=5\nALGORITMO_REEMPLAZO=CLOCK-M\nPATH_QUERIES=/home/utnso/query_control/queries\nPATH_SCRIPTS=../query_control/queries\nLOG_LEVEL=DEBUG" > worker2.config
echo -e "IP_MASTER=${IP_MASTER}\nPUERTO_MASTER=9001\nIP_STORAGE=${IP_STORAGE}\nPUERTO_STORAGE=9002\nTAM_MEMORIA=64\nRETARDO_MEMORIA=15\nALGORITMO_REEMPLAZO=CLOCK-M\nPATH_QUERIES=/home/utnso/query_control/queries\nPATH_SCRIPTS=../query_control/queries\nLOG_LEVEL=DEBUG" > worker3.config
echo -e "IP_MASTER=${IP_MASTER}\nPUERTO_MASTER=9001\nIP_STORAGE=${IP_STORAGE}\nPUERTO_STORAGE=9002\nTAM_MEMORIA=96\nRETARDO_MEMORIA=15\nALGORITMO_REEMPLAZO=LRU\nPATH_QUERIES=/home/utnso/query_control/queries\nPATH_SCRIPTS=../query_control/queries\nLOG_LEVEL=DEBUG" > worker4.config
echo -e "IP_MASTER=${IP_MASTER}\nPUERTO_MASTER=9001\nIP_STORAGE=${IP_STORAGE}\nPUERTO_STORAGE=9002\nTAM_MEMORIA=160\nRETARDO_MEMORIA=10\nALGORITMO_REEMPLAZO=LRU\nPATH_QUERIES=/home/utnso/query_control/queries\nPATH_SCRIPTS=../query_control/queries\nLOG_LEVEL=DEBUG" > worker5.config
echo -e "IP_MASTER=${IP_MASTER}\nPUERTO_MASTER=9001\nIP_STORAGE=${IP_STORAGE}\nPUERTO_STORAGE=9002\nTAM_MEMORIA=192\nRETARDO_MEMORIA=15\nALGORITMO_REEMPLAZO=CLOCK-M\nPATH_QUERIES=/home/utnso/query_control/queries\nPATH_SCRIPTS=../query_control/queries\nLOG_LEVEL=DEBUG" > worker6.config
echo "--- worker1.config ---"
cat worker1.config
echo ""
echo "--- worker2.config ---"
cat worker2.config
echo ""
echo "--- worker3.config ---"
cat worker3.config
echo ""
echo "--- worker4.config ---"
cat worker4.config
echo ""
echo "--- worker5.config ---"
cat worker5.config
echo ""
echo "--- worker6.config ---"
cat worker6.config
EOF

echo ""
echo "=== STORAGE ==="
sshpass -p "$CONTRASENA" ssh -o StrictHostKeyChecking=no -o LogLevel=ERROR "${USUARIO}@${IP_STORAGE}" 'bash -s' << EOF
cd ${RUTA_BASE}/storage
echo -e "PUERTO_ESCUCHA=9002\nFRESH_START=FALSE\nPUNTO_MONTAJE=/home/utnso/storage\nRETARDO_OPERACION=100\nRETARDO_ACCESO_BLOQUE=10\nLOG_LEVEL=DEBUG" > storage.config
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
echo "#          Opción 8 - ESTABILIDAD [Test 8]             #"
echo "########################################################"
echo ""
echo "============================  1  ============================"
echo "./bin/storage storage.config"
echo ""
echo "============================  2  ============================"
echo "./bin/master master.config"
echo ""
echo "============================  3  ============================"
echo "Ejecutar en segundo plano 25 instancias de cada Query de Aging, todas con prioridad 20"
echo "En la carpeta query_control ejecutar : chmod +x estabilidad.sh"
echo "Luego Ejecutar : ./estabilidad.sh"
echo ""
echo "============================  4  ============================"
echo "Esperar entre 30 y 60 segundos e iniciar los workers  1 y 2"
echo "./bin/worker worker1.config 1"
echo "./bin/worker worker2.config 2"
echo ""
echo "============================  5  ============================"
echo "Esperar entre 30 y 60 segundos e iniciar los workers  3 y 4"
echo "./bin/worker worker3.config 3"
echo "./bin/worker worker4.config 4"
echo ""
echo "============================  6  ============================"
echo "Esperar entre 30 y 60 segundos e iniciar los workers  5 y 6"
echo "./bin/worker worker5.config 5"
echo "./bin/worker worker6.config 6"
echo ""
echo "============================  7  ============================"
echo "Esperar la finalización de las queries."
echo ""
