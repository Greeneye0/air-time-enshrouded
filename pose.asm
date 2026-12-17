.code
EXTERN AirTimePose:PROC
PoseEntry PROC
    mov r9, rsi
    jmp AirTimePose
PoseEntry ENDP
EXTERN AirTimeSteering:PROC
SteeringEntry PROC
    ; Native glider lookup keeps the system and optional PlayerInput in the frame.
    mov r8, [rbp+1670h]
    mov r9, [rbp+10h]
    sub rsp, 28h
    mov rax, [rbp-28h]
    mov [rsp+20h], rax
    call AirTimeSteering
    add rsp, 28h
    ret
SteeringEntry ENDP
EXTERN AirTimeDiveInput:PROC
DiveInputEntry PROC
    mov r8, r13
    lea r9, [rbp+58h]
    sub rsp, 38h
    mov [rsp+20h], rdi
    mov [rsp+28h], r15
    call AirTimeDiveInput
    add rsp, 38h
    ret
DiveInputEntry ENDP
END
