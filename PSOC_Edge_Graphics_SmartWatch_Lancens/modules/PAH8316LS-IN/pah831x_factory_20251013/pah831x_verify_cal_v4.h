#ifndef __PAH831X_VERIFY_CAL_REG_V3_H
#define __PAH831X_VERIFY_CAL_REG_V3_H
#endif

// c
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>



//#define PAH831X_1LED_TYPE 
#define PAH831X_2LED_TYPE 


#define LED_CH_0 0x01
#define LED_CH_1 0x02
#define LED_CH_2 0x04
#define LED_CH_3 0x08
#define LED_CH_4 0x10
#define LED_CH_5 0x20

#define PD_CH_0 0x01
#define PD_CH_1 0x02
#define PD_CH_2 0x04
#define PD_CH_3 0x08

#ifdef PAH831X_1LED_TYPE

///////////////////////////
//------------1LED---------
//          PD_1
//          PD_2
//  LED_GREEN_1 LED_IR
//  LED_R       LED_GREEN_2
//          PD_3
//          PD_4
///////////////////////////////
//------------1LED---------
#define LED_GREEN_1 LED_CH_2
#define LED_GREEN_2 LED_CH_2
#define LED_IR1      LED_CH_0
#define LED_R1       LED_CH_1

#define LED_IR2     0x00
#define LED_R2      0x00

#define PD_1  PD_CH_3//PD_CH_2
#define PD_2  PD_CH_0//PD_CH_3
#define PD_3  PD_CH_1//PD_CH_0
#define PD_4  PD_CH_2//PD_CH_1

#endif


#ifdef PAH831X_2LED_TYPE
//------------2LED---------
//    PD_1            PD_2
//  LED_GREEN_1    LED_IR1
//  LED_R1          LED_GREEN_1
//  LED_GREEN_2    LED_IR2
//  LED_R2          LED_GREEN_2
//    PD_3           PD_4
///////////////////////////////


//------------2LED---------
#define LED_GREEN_1 LED_CH_2
#define LED_GREEN_2 LED_CH_5
#define LED_IR1     LED_CH_0
#define LED_R1      LED_CH_1
#define LED_IR2     LED_CH_3
#define LED_R2      LED_CH_4

#define PD_1  PD_CH_2//PD_CH_3
#define PD_2  PD_CH_3//PD_CH_0
#define PD_3  PD_CH_1//PD_CH_2
#define PD_4  PD_CH_0//PD_CH_1


#endif




//dac_data
#define CH_A_LED_DAC_1_LEDSide_A    (0x63)
#define CH_B_LED_DAC_1_LEDSide_A    (0x54)
#define CH_C_LED_DAC_1_LEDSide_A    (0x7F)
#define CH_D_LED_DAC_1_LEDSide_A    (0x73)
#define CH_E_LED_DAC_1_LEDSide_A    (0x45)
#define CH_F_LED_DAC_1_LEDSide_A    (0x68)

#define CH_A_LED_DAC_1_LEDSide_B    (0x8D)
#define CH_B_LED_DAC_1_LEDSide_B    (0x8D)
#define CH_C_LED_DAC_1_LEDSide_B    (0x6C)
#define CH_D_LED_DAC_1_LEDSide_B    (0xA0)
#define CH_E_LED_DAC_1_LEDSide_B    (0x78)
#define CH_F_LED_DAC_1_LEDSide_B    (0xAE)



#define CH_A_LED_DAC_2_LED_Side_A    (0x3F)
#define CH_B_LED_DAC_2_LED_Side_A    (0x45)
#define CH_C_LED_DAC_2_LED_Side_A    (0x68)
#define CH_D_LED_DAC_2_LED_Side_A    (0x3F)
#define CH_E_LED_DAC_2_LED_Side_A    (0x45)
#define CH_F_LED_DAC_2_LED_Side_A    (0x68)

#define CH_A_LED_DAC_2_LED_Side_B    (0x3F)
#define CH_B_LED_DAC_2_LED_Side_B    (0x45)
#define CH_C_LED_DAC_2_LED_Side_B    (0x68)
#define CH_D_LED_DAC_2_LED_Side_B    (0x3F)
#define CH_E_LED_DAC_2_LED_Side_B    (0x45)
#define CH_F_LED_DAC_2_LED_Side_B    (0x68)


const uint8_t pah831x_verify_light_leakage_cal_array_2_LED[][2] = {
//    //dac_data
//    { 0x7F, 0x04 },//bank4
//    { 0x2E, 0xFF },
//    { 0x30, 0xFF },
//    { 0x32, 0xFF },
//    { 0x34, 0xFF },
//    { 0x36, 0xFF },
//    { 0x38, 0xFF },
    //PD_Assign
    { 0x7f, 0x01},//bank1
    { 0x35, PD_2+PD_3 },
    { 0x39, PD_1+PD_4 },
    { 0x3D, PD_2+PD_3 },
    { 0x41, PD_1+PD_4 },
    { 0x45, PD_2+PD_3 },
    { 0x49, PD_1+PD_4 },
    { 0x4D, PD_2+PD_3 },
    { 0x51, PD_1+PD_4 },
    { 0x55, PD_2+PD_3 },
    { 0x59, PD_1+PD_4 },
    { 0x5D, PD_2+PD_3 },
    { 0x61, PD_1+PD_4 },
    { 0x65, PD_2+PD_3 },
    //LED_Aassign    
    { 0x7F, 0x04 },//Bank4
    { 0x01, LED_GREEN_1     },
    { 0x04, LED_R1          },
    { 0x07, LED_IR1         },
    { 0x0A, LED_GREEN_2     },
    { 0x0D, LED_R2          },
    { 0x10, LED_IR2         },
    { 0x13, LED_IR1+LED_IR2 },
    { 0x17, LED_GREEN_1     },
    { 0x1A, LED_R1          },
    { 0x1D, LED_IR1         },
    { 0x20, LED_GREEN_2     },
    { 0x23, LED_R2          },
    { 0x26, LED_IR2         },
    { 0x29, LED_IR1+LED_IR2 },
};

const uint8_t pah831x_verify_led_brightness_cal_array_Side_A_2_LED[][2] = {
//    //dac_data
//    { 0x7F, 0x04 },//bank4
//    { 0x2E, CH_A_LED_DAC_2_LED_Side_A },
//    { 0x30, CH_B_LED_DAC_2_LED_Side_A },
//    { 0x32, CH_C_LED_DAC_2_LED_Side_A },
//    { 0x34, CH_D_LED_DAC_2_LED_Side_A },
//    { 0x36, CH_E_LED_DAC_2_LED_Side_A },
//    { 0x38, CH_F_LED_DAC_2_LED_Side_A },
    //PD_Assign
    { 0x7f, 0x01},//bank1
    { 0x35, PD_2   },
    { 0x39, PD_1   },
    { 0x3D, PD_2   },
    { 0x41, PD_1   },
    { 0x45, PD_2   },
    { 0x49, PD_1   },
    { 0x4D, PD_4   },
    { 0x51, PD_3   },
    { 0x55, PD_4   },
    { 0x59, PD_3   },
    { 0x5D, PD_4   },
    { 0x61, PD_3   },
    { 0x65,  PD_2+PD_3  },
    //LED_Aassign    
    { 0x7F, 0x04 },//Bank4
    { 0x01, LED_GREEN_1     },
    { 0x04, LED_R1          },
    { 0x07, LED_IR1         },
    { 0x0A, LED_GREEN_2     },
    { 0x0D, LED_R2          },
    { 0x10, LED_IR2         },
    { 0x13, LED_IR1+LED_IR2 },
    { 0x17, LED_GREEN_1     },
    { 0x1A, LED_R1          },
    { 0x1D, LED_IR1         },
    { 0x20, LED_GREEN_2     },
    { 0x23, LED_R2          },
    { 0x26, LED_IR2         },
    { 0x29, LED_IR1+LED_IR2 },
};
const uint8_t pah831x_verify_led_brightness_cal_array_Side_B_2_LED[][2] = {
//    //dac_data
//    { 0x7F, 0x04 },//bank4            
//    { 0x2E, CH_A_LED_DAC_2_LED_Side_B },
//    { 0x30, CH_B_LED_DAC_2_LED_Side_B },
//    { 0x32, CH_C_LED_DAC_2_LED_Side_B },
//    { 0x34, CH_D_LED_DAC_2_LED_Side_B },
//    { 0x36, CH_E_LED_DAC_2_LED_Side_B },
//    { 0x38, CH_F_LED_DAC_2_LED_Side_B },
    //PD_Assign
    { 0x7f, 0x01},//bank1
    { 0x35, PD_2   },
    { 0x39, PD_1   },
    { 0x3D, PD_2   },
    { 0x41, PD_1   },
    { 0x45, PD_2   },
    { 0x49, PD_1   },
    { 0x4D, PD_4   },
    { 0x51, PD_3   },
    { 0x55, PD_4   },
    { 0x59, PD_3   },
    { 0x5D, PD_4   },
    { 0x61, PD_3   },
    { 0x65, PD_2+PD_3  },
    //LED_Aassign    
    { 0x7F, 0x04 },//Bank4
    { 0x01, LED_GREEN_1     },
    { 0x04, LED_R1          },
    { 0x07, LED_IR1         },
    { 0x0A, LED_GREEN_2     },
    { 0x0D, LED_R2          },
    { 0x10, LED_IR2         },
    { 0x13, LED_IR1+LED_IR2 },
    { 0x17, LED_GREEN_1     },
    { 0x1A, LED_R1          },
    { 0x1D, LED_IR1         },
    { 0x20, LED_GREEN_2     },
    { 0x23, LED_R2          },
    { 0x26, LED_IR2         },
    { 0x29, LED_IR1+LED_IR2 },
};
const uint8_t pah831x_verify_light_leakage_cal_array_1_LED[][2] = {
//    //dac_data
//    { 0x7F, 0x04 },//bank4
//    { 0x2E, 0xFF },
//    { 0x30, 0xFF },
//    { 0x32, 0xFF },
//    { 0x34, 0xFF },
//    { 0x36, 0xFF },
//    { 0x38, 0xFF },
    //PD_Assign
    { 0x7f, 0x01},//bank1
    { 0x35, PD_2+PD_3   },
    { 0x39, PD_1+PD_4   },
    { 0x3D, PD_2+PD_3   },
    { 0x41, PD_1+PD_4   },
    { 0x45, PD_2+PD_3   },
    { 0x49, PD_1+PD_4   },
    { 0x4D, PD_2+PD_3   },
    { 0x51, PD_1+PD_4   },
    { 0x55, PD_2+PD_3   },
    { 0x59, PD_1+PD_4   },
    { 0x5D, PD_2+PD_3   },
    { 0x61, PD_1+PD_4   },
    { 0x65, PD_2+PD_3   },
    //LED_Aassign    
    { 0x7F, 0x04 },//Bank4
    { 0x01, LED_GREEN_1  }, 
    { 0x04, LED_R1       }, 
    { 0x07, LED_IR1      }, 
    { 0x0A, LED_GREEN_2  }, 
    { 0x0D, LED_R1       }, 
    { 0x10, LED_IR1      }, 
    { 0x13, LED_IR1      },//
    { 0x17, LED_GREEN_1  },
    { 0x1A, LED_R1       },
    { 0x1D, LED_IR1      },
    { 0x20, LED_GREEN_2  },
    { 0x23, LED_R1       },
    { 0x26, LED_IR1      },
    { 0x29, LED_IR1 },     
};

const uint8_t pah831x_verify_led_brightness_cal_array_Side_A_1_LED[][2] = {
//    //dac_data
//    { 0x7F, 0x04 },//bank4            
//    { 0x2E, CH_A_LED_DAC_1_LED_Side_A },
//    { 0x30, CH_B_LED_DAC_1_LED_Side_A },
//    { 0x32, CH_C_LED_DAC_1_LED_Side_A },
//    { 0x34, CH_D_LED_DAC_1_LED_Side_A },
//    { 0x36, CH_E_LED_DAC_1_LED_Side_A },
//    { 0x38, CH_F_LED_DAC_1_LED_Side_A },
    //PD_Assign
    { 0x7f, 0x01},//bank1            
    { 0x35, PD_2       },
    { 0x39, PD_1       },
    { 0x3D, PD_2       },
    { 0x41, PD_1       },
    { 0x45, PD_2       },
    { 0x49, PD_1       },
    { 0x4D, PD_4       },
    { 0x51, PD_3       },
    { 0x55, PD_4       },
    { 0x59, PD_3       },
    { 0x5D, PD_4       },
    { 0x61, PD_3       },
    { 0x65, PD_2+PD_3  },    
    //LED_Aassign    
    { 0x7F, 0x04 },//Bank4
    { 0x01, LED_GREEN_1  }, 
    { 0x04, LED_R1       }, 
    { 0x07, LED_IR1      }, 
    { 0x0A, LED_GREEN_2  }, 
    { 0x0D, LED_R1       }, 
    { 0x10, LED_IR1      }, 
    { 0x13, LED_IR1      },//
    { 0x17, LED_GREEN_1  },
    { 0x1A, LED_R1       },
    { 0x1D, LED_IR1      },
    { 0x20, LED_GREEN_2  },
    { 0x23, LED_R1       },
    { 0x26, LED_IR1      },
    { 0x29, LED_IR1      },     
};

const uint8_t pah831x_verify_led_brightness_cal_array_Side_B_1_LED[][2] = {
//    //dac_data
//    { 0x7F, 0x04 },//bank4            
//    { 0x2E, CH_A_LED_DAC_1_LED_Side_B },
//    { 0x30, CH_B_LED_DAC_1_LED_Side_B },
//    { 0x32, CH_C_LED_DAC_1_LED_Side_B },
//    { 0x34, CH_D_LED_DAC_1_LED_Side_B },
//    { 0x36, CH_E_LED_DAC_1_LED_Side_B },
//    { 0x38, CH_F_LED_DAC_1_LED_Side_B },
    //PD_Assign
    { 0x7f, 0x01},//bank1            
    { 0x35, PD_2       },
    { 0x39, PD_1       },
    { 0x3D, PD_2       },
    { 0x41, PD_1       },
    { 0x45, PD_2       },
    { 0x49, PD_1       },
    { 0x4D, PD_4       },
    { 0x51, PD_3       },
    { 0x55, PD_4       },
    { 0x59, PD_3       },
    { 0x5D, PD_4       },
    { 0x61, PD_3       },
    { 0x65, PD_2+PD_3  },    
    //LED_Aassign    
    { 0x7F, 0x04 },//Bank4
    { 0x01, LED_GREEN_1  }, 
    { 0x04, LED_R1       }, 
    { 0x07, LED_IR1      }, 
    { 0x0A, LED_GREEN_2  }, 
    { 0x0D, LED_R1       }, 
    { 0x10, LED_IR1      }, 
    { 0x13, LED_IR1      },//
    { 0x17, LED_GREEN_1  },
    { 0x1A, LED_R1       },
    { 0x1D, LED_IR1      },
    { 0x20, LED_GREEN_2  },
    { 0x23, LED_R1       },
    { 0x26, LED_IR1      },
    { 0x29, LED_IR1      },     
};

const uint8_t pah831x_verify_led_brightness_cal_array_1_LED[][2] = {
//    //dac_data
//    { 0x7F, 0x04 },//bank4            
//    { 0x2E, CH_A_LED_DAC_1_LED_Side_B },
//    { 0x30, CH_B_LED_DAC_1_LED_Side_B },
//    { 0x32, CH_C_LED_DAC_1_LED_Side_B },
//    { 0x34, CH_D_LED_DAC_1_LED_Side_B },
//    { 0x36, CH_E_LED_DAC_1_LED_Side_B },
//    { 0x38, CH_F_LED_DAC_1_LED_Side_B },
    //PD_Assign
    { 0x7f, 0x01},//bank1            
    { 0x35, PD_2       },
    { 0x39, PD_1       },
    { 0x3D, PD_2       },
    { 0x41, PD_1       },
    { 0x45, PD_2       },
    { 0x49, PD_1       },
    { 0x4D, PD_4       },
    { 0x51, PD_3       },
    { 0x55, PD_4       },
    { 0x59, PD_3       },
    { 0x5D, PD_4       },
    { 0x61, PD_3       },
    { 0x65, PD_2+PD_3  },    
    //LED_Aassign    
    { 0x7F, 0x04 },//Bank4
    { 0x01, LED_GREEN_1  }, 
    { 0x04, LED_R1       }, 
    { 0x07, LED_IR1      }, 
    { 0x0A, LED_GREEN_2  }, 
    { 0x0D, LED_R1       }, 
    { 0x10, LED_IR1      }, 
    { 0x13, LED_IR1      },//
    { 0x17, LED_GREEN_1  },
    { 0x1A, LED_R1       },
    { 0x1D, LED_IR1      },
    { 0x20, LED_GREEN_2  },
    { 0x23, LED_R1       },
    { 0x26, LED_IR1      },
    { 0x29, LED_IR1      },     
};



const uint8_t pah831x_verify_ppg_afe_built_in_test[][2] = {
    //dac_data
    //PD_Assign
    { 0x7F, 0x01},//bank1            
    { 0x35, PD_2  },
    { 0x3D, PD_4  },
    { 0x45, PD_3  },
    { 0x4D, PD_1  },
    { 0x65, PD_2+PD_3  },         
};
