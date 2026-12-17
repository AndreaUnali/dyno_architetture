	AREA MORSE_CODE, CODE, READONLY
	THUMB
	EXPORT morse_decode
	IMPORT morse_map

morse_decode
	; controllo casi limite
	CMP R1, #0
	BEQ invalid	; se ho length zero esco
	CMP R1, #5
	BHI invalid	; se ho length è maggiore di 5 esco 
	
	MOV R2, #1	; metto 1 in R2
	LSL R2, R2, R1	; shifto a sinistra i bit di R2 della length in R1
	
	CMP R0, R2
	BHS invalid	; se la potenza è troppo grande
	
	ADD R2, R2, R0	; aggiungo code
	
	LDR R3, =morse_map	; inserisco in R3 l'indirizzo della mappa
	LDRB R0, [R3, R2]	; leggo l'indirizzo della mappa calcolato 
	
	
	BX LR

invalid
	MOV R0, #0x3F
	BX LR
	
	END
