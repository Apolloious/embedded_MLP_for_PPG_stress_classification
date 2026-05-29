/*!
    \file    gd_nn_layer_internal.h
    \brief   internal definitions for the layer
*/

/*
    Copyright (c) 2023, GigaDevice Semiconductor Inc.

    Redistribution and use in source and binary forms, with or without modification,
are permitted provided that the following conditions are met:

    1. Redistributions of source code must retain the above copyright notice, this
       list of conditions and the following disclaimer.
    2. Redistributions in binary form must reproduce the above copyright notice,
       this list of conditions and the following disclaimer in the documentation
       and/or other materials provided with the distribution.
    3. Neither the name of the copyright holder nor the names of its contributors
       may be used to endorse or promote products derived from this software without
       specific prior written permission.

    THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT,
INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY
OF SUCH DAMAGE.
*/

#ifndef GD_NN_LAYER_INTERNAL_H
#define GD_NN_LAYER_INTERNAL_H
#pragma once

#include "gd_nn_layer.h"

/* for GD32H7 to change start_array_address to macro */
#if defined(GD32H7XX) || defined(GD32H77EXW) || defined(GD32H77DXW)
    /* GD32H7 start_array_address is a arr of pointer */
    #define START_ARRAY_ADDR    ((nn_uint8**)layer->start_array_address)[0]
    #define START_DATA_ADDR     ((nn_uint8**)layer->start_array_address)[layer->layer_info->big_weight_store_flag]
#else
    /* not GD32H7 start_array_address is a pointer */
    #define START_ARRAY_ADDR    layer->start_array_address
    #define START_DATA_ADDR     layer->start_array_address
#endif

#pragma pack(4)

typedef struct {
    nn_uint16                       layer_begin_flag;                   /*!< layer_begin_flag */
    nn_uint16                       layer_bytes;                        /*!< layer_bytes */

    nn_operators_type               operator_type;                      /*!< operator type */
    nn_uint8                        layer_id;                           /*!< layer id */
    nn_uint8                        multi_branch_flag;                  /*!< multi_branch_flag type */
    nn_activation_type              activation_type;                    /*!< activation type */

    nn_uint8                        tensor_number;                      /*!< tensor numbers in a layer */
    nn_uint8                        quantization_type;                  /*!< layer id */
    nn_uint8                        big_weight_store_flag;              /*!< in_out_buffer_flag */
    nn_uint8                        special_param_size;                 /*!< special_param_size */
} nn_layer_info;

struct nn_layer {
    nn_layer_info*                  layer_info;

    nn_quantization_paras*          quantization_info;                  /*!< operator type ,need malloc */
    void*                           special_param;                      /*!< activation type  ,need malloc */
    operator_callback               op_cb;                              /*!< operator type */

    nn_uint16                       all_buf_num;                        /*!< for mount buf 4bytes */
    nn_uint8                        in_buf_num;
    nn_uint8                        out_buf_num;

    nn_tensor*                      all_tensor;                         /*!< all tensors in layer ,need malloc */
    struct nn_layer*                next_layer;                         /*!< next layer pointer */

    nn_uint8*                       start_array_address;                /*!< model_paras_arr array head pointer */
};

#pragma pack()

#endif /* GD_NN_LAYER_INTERNAL_H */