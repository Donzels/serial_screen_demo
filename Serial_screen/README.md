# Code Structure
    
    serial screen interaction/  
    ├── Application/          # Application Layer Interfaces  
    │   ├── App_adaptor.c     # User API Implementation  
    │   ├── App_adaptor.h     # Application Layer Header  
    │   ├── XXXXXX.C    
    │   └── XXXXXX.h    
    │  
    ├── Middleware/           # Middleware Abstraction Layer  
    │   ├── Middle_adaptor.c  # Middleware Driver Adapter  
    │   ├── Middle_adaptor.h  # Middleware Adapter Interface  
    │   ├── Middle_normal.c   # Common Middleware Logic  
    │   ├── Middle_normal.h   # Middleware Data Structures  
    │   ├── XXXXXX.C    
    │   └── XXXXXX.h    
    │  
    ├── Driver/               # Hardware Drivers  
    │   ├── TAOJINCHI/              
    │   └── DACHAI/          # DACHAI Chip Driver  
    │       ├── Driver_dachai.c       # Driver Implementation & Registration  
    │       ├── Driver_dachai.h       # Device Structure Definitions  
    │       └── Driver_dachai_config.h# Hardware Configuration           
    │  
    └── Config/               # Global Configuration    
        ├── Serial_screen_config.h    # Project Configuration  
        └── Serial_screen_type.h      # Data Types
***
# Core File Descriptions                           
    Application/App_adaptor.c	       # Provides user API interfaces, including initialization, transmission, and reception  
    Middleware/Middle_adaptor.c	       # Hardware driver adapter, bridges application and driver layers  
    Driver/DACHAI/Driver_dachai.c	       # Low-level driver implementation for DACHAI 
    Config/Serial_screen_type.h	               # Defines core data structures and enumerations for the project
***

# Author
Donzel​  
Email: tzliang@gmail.com  
MCU Platform: GD32F450 Series  
RTOS: FreeRTOS 11.1