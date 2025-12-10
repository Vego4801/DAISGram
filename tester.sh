#! /bin/bash

make clean all

VALGRIND="valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes"
# MV: COMMENT TO PERFORM MEMORY-LEAKING CHECK
VALGRIND=""
OUTPUT_DIR=output_results

rm -rf ${OUTPUT_DIR}

mkdir -p ${OUTPUT_DIR}/blend

BLEND_VALUES=("0.00" "0.25" "0.50" "0.75" "1.00")

for BLEND_VALUE in "${BLEND_VALUES[@]}"
do
   ${VALGRIND} ./main images/blend/blend_a.bmp images/blend/blend_b.bmp blend ${OUTPUT_DIR}/blend/blend_${BLEND_VALUE}.bmp 5 ${BLEND_VALUE}
done

BRIGHTEN_VALUES=("20" "100")

for BRIGHTEN_VALUE in "${BRIGHTEN_VALUES[@]}"
do
   ${VALGRIND} ./main images/dais.bmp FAKE brighten ${OUTPUT_DIR}/dais_brighten_${BRIGHTEN_VALUE}.bmp ${BRIGHTEN_VALUE}
done

mkdir -p ${OUTPUT_DIR}/greenscreen

${VALGRIND} ./main images/greenscreen/gs_4.bmp images/greenscreen/gs_4_bkg.bmp chromakey ${OUTPUT_DIR}/greenscreen/seba_flower.bmp ${BRIGHTEN_VALUE} <<< "226 225 220 50 50 50"
${VALGRIND} ./main images/greenscreen/gs_2.bmp images/greenscreen/gs_2_bkg.bmp chromakey ${OUTPUT_DIR}/greenscreen/dais_matrix.bmp ${BRIGHTEN_VALUE} <<< "144 208 49 100 100 50"

OP_TYPES=("edge" "equalize" "gray" "sharp" "emboss" "warhol")
for OP_TYPE in "${OP_TYPES[@]}"
do
   ${VALGRIND} ./main images/dais.bmp FAKE ${OP_TYPE}  ${OUTPUT_DIR}/dais_${OP_TYPE}.bmp
done

SMOOTH_VALUES=("3" "5" "7")
for SMOOTH_VALUE in "${SMOOTH_VALUES[@]}"
do
   ${VALGRIND} ./main images/dais.bmp FAKE smooth ${OUTPUT_DIR}/dais_smooth_${SMOOTH_VALUE}.bmp ${SMOOTH_VALUE}
done

${VALGRIND} ./main images/fullmoon.bmp FAKE equalize ${OUTPUT_DIR}/fullmoon_equalize.bmp
${VALGRIND} ./main images/equalize/hill.bmp FAKE equalize ${OUTPUT_DIR}/hill_equalize.bmp

########### TENSORS
mkdir -p ${OUTPUT_DIR}/tensors

${VALGRIND} ./main_tensor tensors/t_5_5_2_progressive.txt tensors/t_5_5_2_random.txt + ${OUTPUT_DIR}/tensors/output_sum.txt
${VALGRIND} ./main_tensor tensors/t_5_5_2_progressive.txt tensors/t_5_5_2_random.txt - ${OUTPUT_DIR}/tensors/output_diff.txt
${VALGRIND} ./main_tensor tensors/t_5_5_2_progressive.txt tensors/t_5_5_2_random.txt x ${OUTPUT_DIR}/tensors/output_mul.txt
${VALGRIND} ./main_tensor tensors/t_5_5_2_progressive.txt tensors/t_5_5_2_random.txt d ${OUTPUT_DIR}/tensors/output_div.txt
${VALGRIND} ./main_tensor tensors/t_4_3_2_progressive.txt tensors/t_4_30_2_progressive.txt concat ${OUTPUT_DIR}/tensors/output_concat.txt 1

##### CHECK RESULTS
RESULT_DIR="../results/"


cd ${OUTPUT_DIR}
for file in $(find -type f -name "*.bmp")
do
  echo -e "WORKING ON ${file}"
    FILE_PATH=${RESULT_DIR}${file}

    if [ -f "${FILE_PATH}" ]; then
        echo "EXPECTED: " $(sha256sum -z ${FILE_PATH} | cut -f1 -d ' ')
        echo "RESULT: " $(sha256sum -z ../${OUTPUT_DIR}/${file} | cut -f1 -d ' ')
    fi
    echo -e "\n"
done
