# Shell of the SigmaStudio+ bridge (chapter 5): the sockets behind the ports
# of dsp_core, the heap budget and the network task. No decision lives here.
idf_component_register(SRCS
    "src/socket_handle.cpp"
    "src/lwip_sigma_connection.cpp"
    "src/lwip_sigma_listener.cpp"
    "src/heap_memory_budget.cpp"
    "src/sigma_task.cpp"
    INCLUDE_DIRS "include"
    REQUIRES dsp_core boot_shell lwip heap)
