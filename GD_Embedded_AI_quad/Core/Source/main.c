/*!
    \file    main.c
    \brief    
    
    \version  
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

#include <stdio.h>
#include "gd32h759i_eval.h"
#include "gd_nn_interface.h"
#include "nn_model_configure.h"
#include "nn_model_benchmark.h"
#include "ppg_quad_mlp_preprocess.h"
#include "ppg_test_data.h"

void mpu_config(void);

/* input and output code */
float* input_data = (float*)static_buffer_peak;  
float* output_data_ptr[1];  

volatile error_type debug_ret_error = ok;
volatile float debug_output0 = 0.0f;
volatile float debug_output1 = 0.0f;
volatile float debug_output2 = 0.0f;
volatile float debug_output3 = 0.0f;
volatile int debug_expected_label = -1;
volatile int debug_predicted_class = -1;
volatile int debug_prediction_correct = 0;
volatile int debug_sample_subject = -1;
volatile int debug_sample_row = -1;
volatile int debug_sample_index = -1;
volatile int debug_total_samples = 0;
volatile int debug_correct_count = 0;
volatile float debug_accuracy = 0.0f;
    
/* nn_report init macro */
#define nn_report_init(nn_report, clock, m_name, opera_name) \
    nn_report.core_clock = clock;\
    nn_report.model_name = m_name;\
    nn_report.operator_name = (char**)opera_name;\

/* model reporter instance, if need invoke two models, please create two nn_report*/
nn_model_report_struct nn_report;

/* gd model_paras_array_dict arr, if need invoke two models, please create two buf*/
nn_uint8 model_paras_array_info_buf[8];

/* gd model_paras_array addr and model_paras_data addr */
const nn_uint8* model_paras_array_and_data[2] = {model_paras_arr, model_paras_data};

/* benchmark struct instance */
#if defined (BENCHMARK)
    static  nn_benchmark benchmark;                         
#endif

/* model parameters struct */
static nn_model ppg_quad_mlp_embedded_ai; 

#define nn_model_struct_init(m_struct)\
    m_struct.user_input = input_data;\
    m_struct.user_input_size = INPUT_SIZE * INPUT_TYPE_SIZE;\
    m_struct.user_output = (void**)output_data_ptr;\
    m_struct.user_output_size = OUTPUT_SIZE * OUTPUT_TYPE_SIZE;\
    \
    m_struct.operators_cb_array = func_cb_arr;\
    m_struct.model_paras_array = (const nn_uint8*)model_paras_array_and_data;\
    m_struct.model_paras_array_dict = model_paras_array_info_buf;\
    m_struct.report_ptr = &nn_report; 

/*!
    \brief      main function
    \param[in]  none
    \param[out] none
    \retval     none
*/
int main(void)
{

    /* error_record */
    error_type ret_error = ok;
#if defined(GD32H7XX) || defined(GD32H77D) || defined(GD32H77E)
    /* Enable I-Cache */
    SCB_EnableICache();
    /* Enable D-Cache */
    SCB_EnableDCache();
#endif
    /* systick */
    systick_config();
    /* mpu_config */
    mpu_config();
    
    /* model init */
    nn_model_struct_init(ppg_quad_mlp_embedded_ai);
    ret_error = nn_model_init(&ppg_quad_mlp_embedded_ai);
    if(ret_error != ok) {
        printf("init error: %d\n", ret_error);
        return -1;
    }

    /* report init */
    nn_report_init(nn_report, SystemCoreClock, model_name, operator_name);

    /* MCU Benchmark with PC */
    #if defined (BENCHMARK)

        benchmark_state state = benchmark_ok;
        
        /* init benchmark from up software */
        state = nn_benchmark_init(&benchmark); 
            
        /* run benchmark, receive data from PC */
        state = nn_benchmark_start(&benchmark, &ppg_quad_mlp_embedded_ai);

        if(state != benchmark_ok) {
            return -1;
        }

    /* regular invoke step */
    #else

        int sample_index;
        /* uart init */
        gd_eval_com_init(EVAL_COM);

        debug_total_samples = PPG_TEST_SAMPLE_COUNT;
        debug_correct_count = 0;
        debug_accuracy = 0.0f;

        for(sample_index = 0; sample_index < PPG_TEST_SAMPLE_COUNT; ++sample_index) {
            debug_sample_index = sample_index;
            debug_expected_label = ppg_test_labels[sample_index];
            debug_sample_subject = ppg_test_subjects[sample_index];
            debug_sample_row = ppg_test_rows[sample_index];

            /* Fill model input with one 26-feature sample after training-time preprocessing. */
            ppg_quad_preprocess(ppg_test_features[sample_index], input_data);

            /* model invoke and speed test */
            ret_error = nn_model_invoke(&ppg_quad_mlp_embedded_ai);

            debug_ret_error = ret_error;
            if(ret_error == ok) {
                float max_output;

                debug_output0 = output_data_ptr[0][0];
                debug_output1 = output_data_ptr[0][1];
                debug_output2 = output_data_ptr[0][2];
                debug_output3 = output_data_ptr[0][3];

                debug_predicted_class = 0;
                max_output = debug_output0;
                if(debug_output1 > max_output) {
                    max_output = debug_output1;
                    debug_predicted_class = 1;
                }
                if(debug_output2 > max_output) {
                    max_output = debug_output2;
                    debug_predicted_class = 2;
                }
                if(debug_output3 > max_output) {
                    debug_predicted_class = 3;
                }

                debug_prediction_correct = (debug_predicted_class == debug_expected_label) ? 1 : 0;
                debug_correct_count += debug_prediction_correct;
                debug_accuracy = (float)debug_correct_count / (float)(sample_index + 1);
            } else {
                debug_output0 = -1.0f;
                debug_output1 = -1.0f;
                debug_output2 = -1.0f;
                debug_output3 = -1.0f;
                debug_predicted_class = -1;
                debug_prediction_correct = 0;
                break;
            }
        }

        /* printf report */
        gd_nn_report_printf(ppg_quad_mlp_embedded_ai.report_ptr);

    #endif

    while(1) {
    
    }

}

/*!
    \brief      mpu config function
    \param[in]  none
    \param[out] none
    \retval     none
*/
void mpu_config(void)
{
    mpu_region_init_struct mpu_init_struct;
    mpu_region_struct_para_init(&mpu_init_struct);

    /* disable the MPU */
    ARM_MPU_Disable();
    ARM_MPU_SetRegion(0, 0);

    /* configure the MPU attributes for the entire 4GB area, Reserved, no access */
    /* This configuration is highly recommended to prevent Speculative Prefetching of external memory, 
       which may cause CPU read locks and even system errors */
    mpu_init_struct.region_base_address  = 0x0;
    mpu_init_struct.region_size          = MPU_REGION_SIZE_4GB;
    mpu_init_struct.access_permission    = MPU_AP_NO_ACCESS;
    mpu_init_struct.access_bufferable    = MPU_ACCESS_NON_BUFFERABLE;
    mpu_init_struct.access_cacheable     = MPU_ACCESS_NON_CACHEABLE;
    mpu_init_struct.access_shareable     = MPU_ACCESS_SHAREABLE;
    mpu_init_struct.region_number        = MPU_REGION_NUMBER0;
    mpu_init_struct.subregion_disable    = 0x87;
    mpu_init_struct.instruction_exec     = MPU_INSTRUCTION_EXEC_NOT_PERMIT;
    mpu_init_struct.tex_type             = MPU_TEX_TYPE0;
    mpu_region_config(&mpu_init_struct);
    mpu_region_enable();

    /* enable the MPU */
    ARM_MPU_Enable(MPU_MODE_PRIV_DEFAULT);
}

/* retarget the C library printf function to the USART */
#if defined(__GNUC__) && !defined(__clang__)/* For GNU GCC compiler */
/* retarget the C library printf function to the USART, in Eclipse GCC environment */
int __io_putchar(int ch)
{
    usart_data_transmit(EVAL_COM, (uint8_t) ch );
    while(RESET == usart_flag_get(EVAL_COM, USART_FLAG_TBE));
    return ch;
}
#else
/* retarget the C library printf function to the USART */
int fputc(int ch, FILE *f)
{
    usart_data_transmit(EVAL_COM, (uint8_t)ch);
    while(RESET == usart_flag_get(EVAL_COM, USART_FLAG_TBE));

    return ch;
}
#endif /* defined(__GNUC__) && !defined(__clang__) */
