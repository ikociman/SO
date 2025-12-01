#!/bin/bash

#./bin/query_control query_control.config FIFO_1 4 > FIFO_1 2>&1 &
#./bin/query_control query_control.config FIFO_2 3 > FIFO_2 2>&1 &
#./bin/query_control query_control.config FIFO_3 5 > FIFO_3 2>&1 &
#./bin/query_control query_control.config FIFO_4 1 > FIFO_4 2>&1 &

#tail -f FIFO_1 FIFO_2 FIFO_3 FIFO_4 &
#TAIL_PID=$!

#wait %1 %2 %3 %4

#kill $TAIL_PID 2>/dev/null
#rm -f FIFO_1 FIFO_2 FIFO_3 FIFO_4

echo "Configuracion lista para test 2, una vez que estn levantadas 2 instnacias de workers, 1 de master y 1 de storage ejecutar en 4 terminales :"
echo ""
echo "./bin/query_control query_control.config AGING_1 4"
echo "./bin/query_control query_control.config AGING_2 3"
echo "./bin/query_control query_control.config AGING_3 5"
echo "./bin/query_control query_control.config AGING_4 1"
echo ""
echo ""