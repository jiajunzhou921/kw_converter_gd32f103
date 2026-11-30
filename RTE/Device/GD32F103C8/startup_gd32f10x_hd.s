; GD32F10x DFP 2.3.0 resolves its HD Startup component for GD32F103C8.
; Keep that RTE entry, but assemble the official MD vector table for this MCU.
; The included MD source must not be assembled a second time.
; Build working directory is the project root, as used by uVision.
                GET RTE/Device/GD32F103C8/startup_gd32f10x_md.s
                END
