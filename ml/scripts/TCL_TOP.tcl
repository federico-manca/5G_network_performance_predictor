

        open_project -reset top_predictor_apb

        set_top top
     

        add_files Gemm_0.h
        add_files Gemm_1.h
        add_files Gemm_2.h

        add_files Gemm_0.cpp
        add_files Gemm_1.cpp
        add_files Gemm_2.cpp

        add_files Relu_0.h
        add_files Relu_1.h

        add_files Relu_0.cpp
        add_files Relu_1.cpp

        add_files my_types.h
        add_files my_sizes.h

        add_files parameters_Gemm_0.h 
        add_files parameters_Gemm_1.h 
        add_files parameters_Gemm_2.h 

        add_files top.cpp

        

        open_solution -reset "solution1"

        set_part {xck26-sfvc784-2LV-c}
        create_clock -period 10 -name default

        config_compile -enable_auto_rewind=0
        config_schedule -enable_dsp_full_reg=0


        csynth_design       
        export_design -format ip_catalog
                
                
        close_project
                
        exit