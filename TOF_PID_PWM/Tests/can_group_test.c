/** @file can_group_test.c
 * @brief Testet echte main-Helfer mit einem CAN-Sendemock ohne Hardware.
 */
#define main firmware_main
#include "../main.c"
#undef main
#define CHECK(x) do { if (!(x)) return __LINE__; } while (0)
static unsigned sends;
static uint32_t sent_id;
static uint8_t sent_data[8];
static CANLIB_TxResult_t send_result=CANLIB_TX_ACCEPTED;
CANLIB_TxResult_t CANLIB_SendWithId(uint32_t id, const uint8_t *data, uint8_t length)
{
    ++sends; sent_id=id;
    if (length!=8) { return CANLIB_TX_ERROR; }
    for (unsigned i=0;i<8;++i) { sent_data[i]=data[i]; }
    return send_result;
}
/** @brief Echter UART-Parserpfad, einschliesslich CRC und Parameteruebernahme. */
static uint8_t wire[13];
static unsigned wire_index=13U;
int16_t UARTLIB_ReadByte(void)
{
    return wire_index<13U ? wire[wire_index++] : -1;
}
static void put_wire(unsigned index,int16_t value)
{
    uint16_t raw=(uint16_t)value;
    wire[index]=(uint8_t)raw; wire[index+1U]=(uint8_t)(raw>>8U);
}
static void receive_uart_parameters(const UARTPROTO_Command_t *request,uint32_t now)
{
    uint16_t crc;
    wire[0]=0xA5; wire[1]=0x5A; wire[2]=request->group;
    put_wire(3U,request->setpoint); put_wire(5U,request->kp);
    put_wire(7U,request->ki); put_wire(9U,request->kd);
    crc=UARTPROTO_Crc(wire,11U); wire[11]=(uint8_t)crc; wire[12]=(uint8_t)(crc>>8U);
    wire_index=0U;
    TOF_UARTReceive(now);
}
int can_group_test(void)
{
    static CANLIB_Message_t m;
    static UARTPROTO_Command_t request={1,0,33,10,2};
    PIDinit(&height_pid,0.33f,0.1f,0.02f,0.05f);
    CHECK(UART_Group==0);
    CHECK(TOF_CAN_SendDistance(50,150)==CANLIB_TX_ERROR && sends==0);
    TOF_UARTApply(&request);
    CHECK(UART_Group==1 && UART_Setpoint_mm==0 && TOF_Setpoint_mm==0 && !can_setpoint_valid);
    m.id=CANLIB_RX_ID; m.id_bits=CANLIB_ID_BITS; m.dlc=3; m.length=3;
    m.data[0]=1; m.data[1]=150; m.data[2]=0;
    CHECK(TOF_CAN_ApplySetpoint(&m) && TOF_Setpoint_mm==150 && can_setpoint_valid);
    CHECK(can_setpoint_count==1);
    CHECK(TOF_CAN_SendDistance(50,150)==CANLIB_TX_ACCEPTED && sends==1 && sent_id==0x101);
    CHECK(sent_data[0]==0 && sent_data[1]==50 && sent_data[2]==150 && sent_data[3]==0);
    CHECK(sent_data[4]==150 && sent_data[5]==0 && sent_data[6]==2 && sent_data[7]==1);
    send_result=CANLIB_TX_BUSY;
    CHECK(TOF_CAN_SendDistance(50,150)==CANLIB_TX_BUSY);
    send_result=CANLIB_TX_ACCEPTED;
    CHECK(TOF_CAN_SendDistance(50,150)==CANLIB_TX_ACCEPTED && sent_data[0]==1);
    m.data[0]=2; CHECK(!TOF_CAN_ApplySetpoint(&m) && TOF_Setpoint_mm==150);
    m.data[0]=1; m.data[1]=0x2D; m.data[2]=1;
    CHECK(!TOF_CAN_ApplySetpoint(&m) && TOF_Setpoint_mm==150); /* 301 */
    m.data[1]=255; m.data[2]=255;
    CHECK(!TOF_CAN_ApplySetpoint(&m)); /* -1 */
    m.data[1]=0; m.data[2]=0;
    CHECK(TOF_CAN_ApplySetpoint(&m) && TOF_Setpoint_mm==0 && can_setpoint_valid);
    m.id=0x101; CHECK(!TOF_CAN_ApplySetpoint(&m)); m.id=CANLIB_RX_ID;
    m.id_bits=29; CHECK(!TOF_CAN_ApplySetpoint(&m)); m.id_bits=CANLIB_ID_BITS;
    for (unsigned n=0;n<=8;++n) {
        if (n==3) continue;
        m.length=n; m.dlc=n; CHECK(!TOF_CAN_ApplySetpoint(&m));
    }
    m.length=3; m.dlc=3;
    CHECK(!TOF_CAN_ApplySetpoint(NULL));
    request.group=32; TOF_UARTApply(&request);
    CHECK(!can_setpoint_valid && TOF_Setpoint_mm==0);
    CHECK(!TOF_CAN_ApplySetpoint(&m));
    m.data[0]=32; m.data[1]=0x2C; m.data[2]=1;
    CHECK(TOF_CAN_ApplySetpoint(&m) && TOF_Setpoint_mm==300);
    CHECK(TOF_CAN_SendDistance(0,300)==CANLIB_TX_ACCEPTED && sent_id==0x120);
    TOF_UARTApply(&request); CHECK(can_setpoint_valid && TOF_Setpoint_mm==300);
    request.setpoint=200; TOF_UARTApply(&request);
    CHECK(TOF_Setpoint_mm==200 && !TOF_CAN_ApplySetpoint(&m));
    request.setpoint=0; TOF_UARTApply(&request);
    CHECK(!can_setpoint_valid && TOF_Setpoint_mm==0);
    CHECK(TOF_CAN_ApplySetpoint(&m) && TOF_Setpoint_mm==300);
    PIDclear(&height_pid); /* Fresh starting state only for this independent test. */
    /* Reproduce repeated UART profile updates: constant parameters, changing target. */
    request.group=31; request.setpoint=210; request.kp=10; request.ki=10; request.kd=0;
    TOF_UARTApply(&request);
    height_pid.TA=0.05f;
    float output=0.0f;
    for (unsigned i=0;i<100;++i) {
        request.setpoint=(int16_t)(210+i%2);
        TOF_UARTApply(&request);
        output=PIDrun(&height_pid,(float)TOF_Setpoint_mm-80.0f);
    }
    CHECK(output>78.0f && output<79.0f);
    CHECK(height_pid.ISUM>65.0f && height_pid.ISUM<66.0f);
    /* CAN target updates and group changes both retain I. */
    request.setpoint=0; TOF_UARTApply(&request);
    height_pid.ISUM=123.0f;
    m.data[0]=31; m.data[1]=150; m.data[2]=0;
    CHECK(TOF_CAN_ApplySetpoint(&m) && height_pid.ISUM==123.0f);
    m.data[1]=160;
    CHECK(TOF_CAN_ApplySetpoint(&m) && height_pid.ISUM==123.0f);
    request.group=30; TOF_UARTApply(&request);
    CHECK(height_pid.ISUM==123.0f);
    /* Every field can change without discarding the existing weighted I. */
    height_pid.ISUM=25.0f;
    request.kp=20; TOF_UARTApply(&request); CHECK(height_pid.ISUM==25.0f);
    request.ki=20; TOF_UARTApply(&request); CHECK(height_pid.ISUM==25.0f);
    request.kd=3; TOF_UARTApply(&request); CHECK(height_pid.ISUM==25.0f && !height_pid.started);
    request.group=29; TOF_UARTApply(&request); CHECK(height_pid.ISUM==25.0f);
    request.setpoint=175; TOF_UARTApply(&request); CHECK(height_pid.ISUM==25.0f);
    request.setpoint=0; TOF_UARTApply(&request);
    CHECK(height_pid.ISUM==25.0f && !can_setpoint_valid);
    for (unsigned i=0;i<10;++i) { TOF_PIDHold(); CHECK(height_pid.ISUM==25.0f); }
    /* KI change affects only future increments: .2 * .05 * 10 = .1 percent. */
    height_pid.TA=0.05f;
    (void)PIDrun(&height_pid,10.0f);
    CHECK(height_pid.ISUM>25.099f && height_pid.ISUM<25.101f);
    request.ki=-10; TOF_UARTApply(&request);
    CHECK(height_pid.ISUM>25.099f && height_pid.ISUM<25.101f);
    (void)PIDrun(&height_pid,10.0f);
    CHECK(height_pid.ISUM>25.049f && height_pid.ISUM<25.051f);
    /* KI=0 resets immediately, even with CAN waiting or an identical packet. */
    request.ki=0; TOF_UARTApply(&request); CHECK(height_pid.ISUM==0.0f);
    height_pid.ISUM=12.0f; TOF_UARTApply(&request); CHECK(height_pid.ISUM==0.0f);
    height_pid.ISUM=12.0f; TOF_PIDHold(); CHECK(height_pid.ISUM==0.0f);
    request.ki=10; TOF_UARTApply(&request); CHECK(height_pid.ISUM==0.0f);
    (void)PIDrun(&height_pid,10.0f);
    CHECK(height_pid.ISUM>0.049f && height_pid.ISUM<0.051f);
    /* KP-only edits through actual bytes -> CRC parser -> Apply -> PIDrun. */
    PIDinit(&height_pid,0.1f,0.1f,0.0f,0.05f);
    request.group=31; request.setpoint=210; request.kp=10; request.ki=10; request.kd=0;
    receive_uart_parameters(&request,500000U);
    for (unsigned i=0;i<50;++i) { (void)PIDrun(&height_pid,100.0f); }
    CHECK(height_pid.ISUM>24.999f && height_pid.ISUM<25.001f);
    uint32_t zero_count=uart_ki_zero_count;
    for (unsigned i=0;i<50;++i) {
        request.kp=i%2U ? 10 : 80;
        receive_uart_parameters(&request,500050U+50U*i);
        float u=PIDrun(&height_pid,0.0f);
        CHECK(u>24.999f && u<25.001f);
        CHECK(height_pid.ISUM>24.999f && height_pid.ISUM<25.001f);
    }
    CHECK(uart_ki_zero_count==zero_count && height_pid.fault_count==0U);
    request.ki=0;
    receive_uart_parameters(&request,503000U);
    CHECK(height_pid.ISUM==0.0f && uart_ki_zero_count==zero_count+1U);
    /* Scope admission uses filtered actual value and inclusive +/-10-mm band. */
    initedTOF=true; UART_Setpoint_mm=200; TOF_Setpoint_mm=200;
    CHECK(!TOF_ShouldShowScope(189U,189U));
    CHECK(TOF_ShouldShowScope(190U,190U));
    CHECK(TOF_ShouldShowScope(200U,200U));
    CHECK(TOF_ShouldShowScope(210U,210U));
    CHECK(!TOF_ShouldShowScope(211U,211U));
    CHECK(!TOF_ShouldShowScope(200U,180U)); /* Raw alone is not enough. */
    CHECK(TOF_ShouldShowScope(180U,200U)); /* Same mean as the PID. */
    CHECK(!TOF_ShouldShowScope(TOF_VL53L0X_OUT_OF_RANGE,200U));
    CHECK(!TOF_ShouldShowScope(200U,TOF_VL53L0X_OUT_OF_RANGE));
    CHECK(!TOF_ShouldShowScope(UINT16_MAX,200U));
    initedTOF=false; CHECK(!TOF_ShouldShowScope(200U,200U)); initedTOF=true;
    UART_Setpoint_mm=0; can_setpoint_valid=false;
    CHECK(!TOF_ShouldShowScope(200U,200U));
    can_setpoint_valid=true; CHECK(TOF_ShouldShowScope(200U,200U));
    TOF_Setpoint_mm=0;
    CHECK(TOF_ShouldShowScope(0U,0U));
    CHECK(TOF_ShouldShowScope(10U,10U));
    CHECK(!TOF_ShouldShowScope(11U,11U));
    TOF_Setpoint_mm=300;
    CHECK(TOF_ShouldShowScope(290U,290U));
    CHECK(TOF_ShouldShowScope(310U,310U));
    CHECK(!TOF_ShouldShowScope(311U,311U));
    return 0;
}
