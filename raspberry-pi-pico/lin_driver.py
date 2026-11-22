from machine import UART, Pin
import time
import param_doorPanel


LIN_MAX_DATA_LENGTH		= 8
LIN_BAUDRATE            = 9600


class lin_driver:

    def __init__(self, uart_id=0, tx_pin=0, rx_pin=1, baudrate=9600):

        self.uart_id = uart_id
        self.tx_pin = tx_pin
        self.rx_pin = rx_pin
        self.baudrate = baudrate

        self.uart = UART(uart_id, 
                         baudrate=baudrate, 
                         bits=8, 
                         parity=None, 
                         stop=1, 
                         tx=Pin(tx_pin), 
                         rx=Pin(rx_pin), 
                         rxbuf=256
                        )

        self.uart.irq(handler=self.__irq_rx_handler, trigger=UART.IRQ_RXIDLE)

        self.rx_flag = False
        self.rx_buffer = bytearray(LIN_MAX_DATA_LENGTH)


    def __irq_rx_handler(self):
        self.rx_flag = 1

    #LIN break - at least 13 bits
    def __send_break(self):
        #wait for UART is not busy
        self.uart.flush()
        #keep UART break for 13 bits to dominant
        #9600 bits per a second -> how much in micro seconds
        micro_bits = 1000000 / LIN_BAUDRATE
        self.uart.sendbreak()
        time.sleep_us(13*micro_bits)
        #keep break 1 bit tp recessive
        self.uart.sendbreak()
        time.sleep_us(1*micro_bits)

    
    #calculate protected ID : P1 P0 ID5 ID4 ID3 ID2 ID1 ID0
    #P0 = ID0^ID1^ID2^ID4, P1 = ~(ID1^ID3^ID4^ID5)
    def __LIN_PIDCalculation(id):
        
        id_buf = bytearray(6)
        for i in range(6):
            id_buf[i] = (id >> i) & 0x01

        p0 = (id_buf[0] ^ id_buf[1] ^ id_buf[2] ^ id_buf[4]) & 0x01
        p1 = ~(id_buf[1] ^ id_buf[3] ^ id_buf[4] ^ id_buf[5]) & 0x01

        pid = id & 0x3F
        pid |= (p0 << 6) | (p1 << 7)

        return pid


    #Calculate checksum :  0xFF - sum of all + pid
    def __checksum(data, pid=None):
        total = 0

        if pid is not None:
            total += pid

        for b in data:
            total += b
            total = (total & 0xFF) + (total >> 8)

        return (~total) & 0xFF


    #start LIN communication by sending a LIN Header : break, synch:0x55, PID
    def LIN_Master_SendHeaderFrame(self,id):

        #calculate PID
        pid = self.__LIN_PIDCalculation(id)

        #send LIN break
        self.__send_break()
	
        #send synch
        sync = 0x55
        if self.uart.write(sync) == None :
            return param_doorPanel.ERROR
	
        #send PID
        if self.uart.write(pid) == None :
            return param_doorPanel.ERROR

        return param_doorPanel.SUCCESS


    #master send data, ID, data, length - send checksum too
    def LIN_Master_Response(self, id, data):

        #check data length
        if len(data) > LIN_MAX_DATA_LENGTH:
            return param_doorPanel.ERROR

        #calculate PID
        pid = self.__LIN_PIDCalculation(id)
        #Calculate enhanced checksum
        checksum = self.__checksum(data, pid)

        #send LIN Header frame
        if self.LIN_Master_SendHeaderFrame(id) == param_doorPanel.ERROR:
            return param_doorPanel.ERROR

        #send data
        if self.uart.write(data) == None:
            return param_doorPanel.ERROR

        #send enhanced checksum
        if self.uart.write(checksum) == None:
            return param_doorPanel.ERROR

        return param_doorPanel.SUCCESS


        
    #master request data - get data and checksum
    def LIN_Master_Request(self, id, size):

        #send LIN Header frame
        if self.LIN_Master_SendHeaderFrame(id) == param_doorPanel.ERROR:
            return None

        # Wait for slave response
        time.sleep_ms(20)

        #Receive data
        #wait for interrupt
        while not(self.rx_flag):
            pass
        #clear rx ISR flag
        rx_flag = 0
        #read data 
        rx_buffer = self.uart.read()
        #data length
        data_length = len(rx_buffer)
        #check data length
        if data_length > (size + 1):
            return None

        # check checksum 
        rx_checksum = rx_buffer[-1]
        #calculate PID
        pid = self.__LIN_PIDCalculation(id)
        #Calculate enhanced checksum
        data = rx_buffer[:-1]
        cal_checksum = self.__checksum(data, pid)
        #check receiving data correctly
        if rx_checksum != cal_checksum:
            return None

        #return lin slave data array
        return data
