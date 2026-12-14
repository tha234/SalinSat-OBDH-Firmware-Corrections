/*
 * i2c.c
 * 
 * Copyright The OBDH 2.0 Contributors.
 * 
 * This file is part of OBDH 2.0.
 * 
 * OBDH 2.0 is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 * 
 * OBDH 2.0 is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 * 
 * You should have received a copy of the GNU General Public License
 * along with OBDH 2.0. If not, see <http:/\/www.gnu.org/licenses/>.
 * 
 */

/**
 * \brief I2C driver implementation.
 * 
 * \author Gabriel Mariano Marcelino <gabriel.mm8@gmail.com>
 * 
 * \version 1.0.0
 * 
 * \date 2019/12/07
 * 
 * \addtogroup i2c
 * \{
 */

#include <hal/usci_b_i2c.h>
#include <hal/gpio.h>
#include <hal/ucs.h>

#include <config/config.h>
#include <system/sys_log/sys_log.h>

#include "i2c.h"

/* A01-T1 - Temporary fault injection */
//static volatile uint8_t test_force_start_timeout = 0U;

int i2c_init(i2c_port_t port, i2c_config_t config)
{
    int err = 0;

    switch(config.speed_hz)
    {
        case USCI_B_I2C_SET_DATA_RATE_100KBPS:      break;
        case USCI_B_I2C_SET_DATA_RATE_400KBPS:      break;
        default:
        #if defined(CONFIG_DRIVERS_DEBUG_ENABLED) && (CONFIG_DRIVERS_DEBUG_ENABLED == 1)
            sys_log_print_event_from_module(SYS_LOG_ERROR, I2C_MODULE_NAME, "Invalid transfer rate!");
            sys_log_new_line();
        #endif /* CONFIG_DRIVERS_DEBUG_ENABLED */
            err = -1;   /* Invalid transfer rate */
            break;
    }

    if (err == 0)
    {
        uint16_t base_address = UINT16_MAX;

        switch(port)
        {
            case I2C_PORT_0:
                base_address = USCI_B0_BASE;
                GPIO_setAsPeripheralModuleFunctionInputPin(GPIO_PORT_P2, GPIO_PIN1 + GPIO_PIN2);
                break;
            case I2C_PORT_1:
                base_address = USCI_B1_BASE;
                GPIO_setAsPeripheralModuleFunctionInputPin(GPIO_PORT_P8, GPIO_PIN5 + GPIO_PIN6);
                break;
            case I2C_PORT_2:
                base_address = USCI_B2_BASE;
                GPIO_setAsPeripheralModuleFunctionInputPin(GPIO_PORT_P9, GPIO_PIN5 + GPIO_PIN6);
                break;
            default:
            #if defined(CONFIG_DRIVERS_DEBUG_ENABLED) && (CONFIG_DRIVERS_DEBUG_ENABLED == 1)
                sys_log_print_event_from_module(SYS_LOG_ERROR, I2C_MODULE_NAME, "Invalid port!");
                sys_log_new_line();
            #endif /* CONFIG_DRIVERS_DEBUG_ENABLED */
                err = -1;   /* Invalid I2C port */
                break;
        }

        if (err == 0)
        {
            USCI_B_I2C_initMasterParam i2c_params;

            i2c_params.selectClockSource    = USCI_B_I2C_CLOCKSOURCE_SMCLK;
            i2c_params.i2cClk               = UCS_getSMCLK();
            i2c_params.dataRate             = config.speed_hz;

            USCI_B_I2C_initMaster(base_address, &i2c_params);

            USCI_B_I2C_disable(base_address);
        }
    }

    return err;
}

int i2c_write(i2c_port_t port, i2c_slave_adr_t adr, uint8_t *data, uint16_t len)
{
    int err = 0;

    /* A02: Invalid address and zero-length transfer*/
    /* Verifies if the slave address is lesser than 7-bits */
    // if (adr <= 128U)
    if(adr > 127U)
    {
        #if defined(CONFIG_DRIVERS_DEBUG_ENABLED) && (CONFIG_DRIVERS_DEBUG_ENABLED == 1)
            sys_log_print_event_from_module(SYS_LOG_ERROR, I2C_MODULE_NAME, "Invalid slave address during write (");
            sys_log_print_hex(adr);
            sys_log_print_msg(")!");
            sys_log_new_line();
        #endif /* CONFIG_DRIVERS_DEBUG_ENABLED */
        err = -1;   /* Invalid slave address */
        return err;
    }

    if(data == NULL)
    {
        #if defined(CONFIG_DRIVERS_DEBUG_ENABLED) && (CONFIG_DRIVERS_DEBUG_ENABLED == 1)
            sys_log_print_event_from_module(SYS_LOG_ERROR, I2C_MODULE_NAME, "Null data pointer during write (");
            sys_log_print_hex(adr);
            sys_log_print_msg(")!");
            sys_log_new_line();
        #endif /* CONFIG_DRIVERS_DEBUG_ENABLED */
        err = -1;   /* Invalid slave address */
        return err;
    }

    if(len == 0U)
    {
        #if defined(CONFIG_DRIVERS_DEBUG_ENABLED) && (CONFIG_DRIVERS_DEBUG_ENABLED == 1)
            sys_log_print_event_from_module(SYS_LOG_ERROR, I2C_MODULE_NAME, "Zero-length I2C during write (");
            sys_log_print_hex(adr);
            sys_log_print_msg(")!");
            sys_log_new_line();
        #endif /* CONFIG_DRIVERS_DEBUG_ENABLED */
        err = -1;   /* Invalid slave address */
        return err;
    }

    // {
    uint16_t base_address = UINT16_MAX;

    switch(port)
    {
        case I2C_PORT_0:    base_address = USCI_B0_BASE;    break;
        case I2C_PORT_1:    base_address = USCI_B1_BASE;    break;
        case I2C_PORT_2:    base_address = USCI_B2_BASE;    break;
        default:
        #if defined(CONFIG_DRIVERS_DEBUG_ENABLED) && (CONFIG_DRIVERS_DEBUG_ENABLED == 1)
            sys_log_print_event_from_module(SYS_LOG_ERROR, I2C_MODULE_NAME, "Invalid port during write!");
            sys_log_new_line();
        #endif /* CONFIG_DRIVERS_DEBUG_ENABLED */
            err = -1;   /* Invalid I2C port */
            break;
    }

    if (err == 0)
    {
        USCI_B_I2C_setSlaveAddress(base_address, adr);

        USCI_B_I2C_setMode(base_address, USCI_B_I2C_TRANSMIT_MODE);

        USCI_B_I2C_enable(base_address);

        if (len == 1U)  /* Single byte */
        {
            if (USCI_B_I2C_masterSendSingleByteWithTimeout(base_address, data[0], I2C_SLAVE_TIMEOUT) == STATUS_SUCCESS)
            {
                /* Delay until transmission completes */
                while(USCI_B_I2C_isBusBusy(base_address) > 0U)
                {
                    ;
                }
            }
            else
            {
            #if defined(CONFIG_DRIVERS_DEBUG_ENABLED) && (CONFIG_DRIVERS_DEBUG_ENABLED == 1)
                sys_log_print_event_from_module(SYS_LOG_WARNING, I2C_MODULE_NAME, "Timeout reached during write!");
                sys_log_new_line();
            #endif /* CONFIG_DRIVERS_DEBUG_ENABLED */
                err = -1;   /* Timeout reached! */
            }
        }
        else            /* Multiple bytes */
        {
            /* Initiate start and send first character */
            if (USCI_B_I2C_masterSendMultiByteStartWithTimeout(base_address, data[0], I2C_SLAVE_TIMEOUT) == STATUS_SUCCESS)
            {
                uint16_t i = 0;
                for(i = 1; i < len; i++)
                {
                    if (USCI_B_I2C_masterSendMultiByteNextWithTimeout(base_address, data[i], I2C_SLAVE_TIMEOUT) != STATUS_SUCCESS)
                    {
                    #if defined(CONFIG_DRIVERS_DEBUG_ENABLED) && (CONFIG_DRIVERS_DEBUG_ENABLED == 1)
                        sys_log_print_event_from_module(SYS_LOG_WARNING, I2C_MODULE_NAME, "Timeout reached during write!");
                        sys_log_new_line();
                    #endif /* CONFIG_DRIVERS_DEBUG_ENABLED */
                        err = -1;   /* Timeout reached! */
                        break;
                    }
                }

                if (err == 0)
                {
                    /* Initiate stop only */
                    if (USCI_B_I2C_masterSendMultiByteStopWithTimeout(base_address, I2C_SLAVE_TIMEOUT) == STATUS_SUCCESS)
                    {
                        /* Delay until transmission completes */
                        while(USCI_B_I2C_isBusBusy(base_address) > 0U)
                        {
                            ;
                        }
                    }
                    else
                    {
                    #if defined(CONFIG_DRIVERS_DEBUG_ENABLED) && (CONFIG_DRIVERS_DEBUG_ENABLED == 1)
                        sys_log_print_event_from_module(SYS_LOG_WARNING, I2C_MODULE_NAME, "Timeout reached during write!");
                        sys_log_new_line();
                    #endif /* CONFIG_DRIVERS_DEBUG_ENABLED */
                        err = -1;   /* Timeout reached! */
                    }
                }
            }
            else
            {
            #if defined(CONFIG_DRIVERS_DEBUG_ENABLED) && (CONFIG_DRIVERS_DEBUG_ENABLED == 1)
                sys_log_print_event_from_module(SYS_LOG_WARNING, I2C_MODULE_NAME, "Timeout reached during write!");
                sys_log_new_line();
            #endif /* CONFIG_DRIVERS_DEBUG_ENABLED */
                err = -1;   /* Timeout reached! */
            }
        }

        USCI_B_I2C_disable(base_address);
    }
    // }
    // else
    // {
    // #if defined(CONFIG_DRIVERS_DEBUG_ENABLED) && (CONFIG_DRIVERS_DEBUG_ENABLED == 1)
    //     sys_log_print_event_from_module(SYS_LOG_ERROR, I2C_MODULE_NAME, "Invalid slave address during write (");
    //     sys_log_print_hex(adr);
    //     sys_log_print_msg(")!");
    //     sys_log_new_line();
    // #endif /* CONFIG_DRIVERS_DEBUG_ENABLED */
    //     err = -1;   /* Invalid slave address */
    // }

    return err;
}

int i2c_read(i2c_port_t port, i2c_slave_adr_t adr, uint8_t *data, uint16_t len)
{
    int err = 0;
    uint16_t timeout = 0;
    uint16_t base_address = UINT16_MAX;
    bool stop_requested = false;

    switch(port)
    {
        case I2C_PORT_0:    base_address = USCI_B0_BASE;    break;
        case I2C_PORT_1:    base_address = USCI_B1_BASE;    break;
        case I2C_PORT_2:    base_address = USCI_B2_BASE;    break;
        default:
        #if defined(CONFIG_DRIVERS_DEBUG_ENABLED) && (CONFIG_DRIVERS_DEBUG_ENABLED == 1)
            sys_log_print_event_from_module(SYS_LOG_ERROR, I2C_MODULE_NAME, "Invalid port during read!");
            sys_log_new_line();
        #endif /* CONFIG_DRIVERS_DEBUG_ENABLED */
            err = -1;   /* Invalid I2C port */
            break;
    }

    /* A02: Invalid address and zero-length transfer*/
    /* Verifies if the slave address is lesser than 7-bits */
    // if (adr <= 128U)
    if(adr > 127U)
    {
        #if defined(CONFIG_DRIVERS_DEBUG_ENABLED) && (CONFIG_DRIVERS_DEBUG_ENABLED == 1)
            sys_log_print_event_from_module(SYS_LOG_ERROR, I2C_MODULE_NAME, "Invalid slave address during read (");
            sys_log_print_hex(adr);
            sys_log_print_msg(")!");
            sys_log_new_line();
        #endif /* CONFIG_DRIVERS_DEBUG_ENABLED */
        err = -1;   /* Invalid slave address */
        return err;
    }

    if(data == NULL)
    {
        #if defined(CONFIG_DRIVERS_DEBUG_ENABLED) && (CONFIG_DRIVERS_DEBUG_ENABLED == 1)
            sys_log_print_event_from_module(SYS_LOG_ERROR, I2C_MODULE_NAME, "Null data pointer during read (");
            sys_log_print_hex(adr);
            sys_log_print_msg(")!");
            sys_log_new_line();
        #endif /* CONFIG_DRIVERS_DEBUG_ENABLED */
        err = -1;   /* Invalid slave address */
        return err;
    }

    if(len == 0U)
    {
        #if defined(CONFIG_DRIVERS_DEBUG_ENABLED) && (CONFIG_DRIVERS_DEBUG_ENABLED == 1)
            sys_log_print_event_from_module(SYS_LOG_ERROR, I2C_MODULE_NAME, "Zero-length I2C during read (");
            sys_log_print_hex(adr);
            sys_log_print_msg(")!");
            sys_log_new_line();
        #endif /* CONFIG_DRIVERS_DEBUG_ENABLED */
        err = -1;   /* Invalid slave address */
        return err;
    }
    // {
        /* A01 - Timeout is never reported correctly */
        // uint16_t base_address = UINT16_MAX;

        // switch(port)
        // {
        //     case I2C_PORT_0:    base_address = USCI_B0_BASE;    break;
        //     case I2C_PORT_1:    base_address = USCI_B1_BASE;    break;
        //     case I2C_PORT_2:    base_address = USCI_B2_BASE;    break;
        //     default:
        //     #if defined(CONFIG_DRIVERS_DEBUG_ENABLED) && (CONFIG_DRIVERS_DEBUG_ENABLED == 1)
        //         sys_log_print_event_from_module(SYS_LOG_ERROR, I2C_MODULE_NAME, "Invalid port during read!");
        //         sys_log_new_line();
        //     #endif /* CONFIG_DRIVERS_DEBUG_ENABLED */
        //         err = -1;   /* Invalid I2C port */
        //         break;
        // }

    if (err == 0)
    {
        USCI_B_I2C_setSlaveAddress(base_address, adr);

        USCI_B_I2C_setMode(base_address, USCI_B_I2C_RECEIVE_MODE);

        USCI_B_I2C_enable(base_address);

        /* A01 - Timeout is never reported correctly */
        //uint16_t timeout = 0;

        /* Starts the transmission */
        HWREG8(base_address + OFS_UCBxCTL1) |= UCTXSTT;

        /* A01 - Timeout is never reported correctly */
        // /* Wait Slave Address ACK */
        // while((HWREG8(base_address + OFS_UCBxCTL1) & UCTXSTT) && (timeout < I2C_SLAVE_TIMEOUT))
        // {
        //     timeout++;
        // }

        /* Wait for START completion */
        // while ((HWREG8(base_address + OFS_UCBxCTL1) & UCTXSTT)
        //     || (test_force_start_timeout != 0U))
        while (HWREG8(base_address + OFS_UCBxCTL1) & UCTXSTT)
        {
            if (++timeout >= I2C_SLAVE_TIMEOUT)
            {
                err = -1;
                goto transfer_failed;
            }
        }

        /* A01-N: reject an address NACK before the normal STOP or RX path. */
        if (HWREG8(base_address + OFS_UCBxIFG) & UCNACKIFG)
        {
            err = -1;
            goto transfer_failed;
        }

        uint16_t i = 0;
        for(i = 0; i < (len - 1U); i++)
        {
            /* A01 - Timeout is never reported correctly */
            // /* Wait to receive data and shift data on buffer */
            // while((!(HWREG8(base_address + OFS_UCBxIFG) & UCRXIFG)) && (timeout < I2C_SLAVE_TIMEOUT))
            // {
            //     timeout++;
            // }
            /* A01 - Timeout is never reported correctly */
            for (;;)
            {
                /* Sample once so a NACK takes priority over RX-ready. */
                const uint8_t flags = HWREG8(base_address + OFS_UCBxIFG);
                if (flags & UCNACKIFG)
                {
                    err = -1;
                    goto transfer_failed;
                }
                if (flags & UCRXIFG)
                {
                    break;
                }
                if (++timeout >= I2C_SLAVE_TIMEOUT) 
                {
                    err = -1;
                    goto transfer_failed;
                }
            }

            /* Receive a byte and increment the pointer */
            data[i] = HWREG8(base_address + OFS_UCBxRXBUF);
        }

        /* Prepares to stop the transmission */
        HWREG8(base_address + OFS_UCBxCTL1) |= UCTXSTP;
        stop_requested = true;
        /* A01 - Timeout is never reported correctly */
        // /* Wait to receive data and shift data on buffer */
        // while((!(HWREG8(base_address + OFS_UCBxIFG) & UCRXIFG)) && (timeout < I2C_SLAVE_TIMEOUT))
        // {
        //     timeout++;
        // }

        /* A01 - Timeout is never reported correctly */
        for (;;)
        {
            /* Sample once so a NACK takes priority over RX-ready. */
            const uint8_t flags = HWREG8(base_address + OFS_UCBxIFG);
            if (flags & UCNACKIFG)
            {
                err = -1;
                goto transfer_failed;
            }
            if (flags & UCRXIFG)
            {
                break;
            }
            if (++timeout >= I2C_SLAVE_TIMEOUT)
            {
                err = -1;
                goto transfer_failed;
            }
        }

        /* Receive a byte and increment the pointer */
        data[i] = HWREG8(base_address + OFS_UCBxRXBUF);

        if (timeout > I2C_SLAVE_TIMEOUT)
        {
        #if defined(CONFIG_DRIVERS_DEBUG_ENABLED) && (CONFIG_DRIVERS_DEBUG_ENABLED == 1)
            sys_log_print_event_from_module(SYS_LOG_WARNING, I2C_MODULE_NAME, "Timeout reached during read!");
            sys_log_new_line();
        #endif /* CONFIG_DRIVERS_DEBUG_ENABLED */
            err = -1;   /* Timeout reached! */
        }
    }
    // }
    // else
    // {
    // #if defined(CONFIG_DRIVERS_DEBUG_ENABLED) && (CONFIG_DRIVERS_DEBUG_ENABLED == 1)
    //     sys_log_print_event_from_module(SYS_LOG_ERROR, I2C_MODULE_NAME, "Invalid slave address during read (");
    //     sys_log_print_hex(adr);
    //     sys_log_print_msg(")!");
    //     sys_log_new_line();
    // #endif /* CONFIG_DRIVERS_DEBUG_ENABLED */
    //     err = -1;   /* Invalid slave address */
    // }

    return err;

    /* A01 - Timeout is never reported correclty */
    transfer_failed:
        /* Attempt to stop */
        timeout = 0;
        /* Avoid requesting STOP twice*/
        if(!stop_requested)
        {
            HWREG8(base_address + OFS_UCBxCTL1) |= UCTXSTP;
        }

        /* Wait for STOP completion*/
        while((HWREG8(base_address + OFS_UCBxCTL1) & UCTXSTP) && (timeout < I2C_SLAVE_TIMEOUT))
        {
            timeout++;
        }

        /* Force I2C disable */
        USCI_B_I2C_disable(base_address);

        /* Clear pending transaction requests */
        HWREG8(base_address + OFS_UCBxCTL1) &= ~(UCTXSTT | UCTXSTP | UCTXNACK);

        /* Clear pending flags */
        HWREG8(base_address + OFS_UCBxIFG) = 0;

        /* Force I2C enable */
        USCI_B_I2C_enable(base_address);

        return -1;
        
}

/** \} End of i2c group */
