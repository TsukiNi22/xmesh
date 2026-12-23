# cmake -DPROGRAM=<xmesh> -DOUTPUT=<folder> -P: the completions of the shells, printed by the program itself
foreach(shell bash zsh fish)
    execute_process(
        COMMAND "${PROGRAM}" --completion ${shell}
        OUTPUT_FILE "${OUTPUT}/xmesh.${shell}"
        RESULT_VARIABLE result
    )
    if(NOT result EQUAL 0)
        message(FATAL_ERROR "${PROGRAM} --completion ${shell} failed: ${result}")
    endif()
endforeach()
