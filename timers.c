 #include <xc.h>

void init_timer0(void)
{
    /* Setting the internal clock source */
    T0CS = 0;
    
    /* Assinging the prescaler to Watchdog Timer */
    PSA = 1;

    TMR0 = 6;
    
    /* The timer interrupt is enabled */
    TMR0IE = 1;
}

void init_timer2(void)
{
    T2CKPS0 = 1;   // 1:16 prescaler
    T2CKPS1 = 1;   // 1:16 prescaler
    PR2 = 250;     // set for ~1ms tick
    TMR2IF = 0;    
    TMR2IE = 1;    // enable interrupt
    TMR2ON = 1;    // start manually
}