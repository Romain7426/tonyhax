// Apache V2 License

/*  
MCP/SD2PSX support added using danhans42's code in his tonyhax_mcp fork: https://github.com/danhans42/tonyhax_mcp/ as a base.

Implements the protocol which can be found here https://gitlab.com/chriz2600/ps1-game-id-transmission utilising the library/code found here https://github.com/Cybdyn-Systems/MemCardPro-ASM .

--Memcard Pro Library Licence Notice--
MemCard Pro Library
Copyright (C) 2021-2024 Cybdyn Systems. All Rights Reserved.
Licensed under the Apache License, Version 2.0 (the "License");
you may not use this file except in compliance with the License.
You may obtain a copy of the License at
http://www.apache.org/licenses/LICENSE-2.0
Unless required by applicable law or agreed to in writing, software
distributed under the License is distributed on an "AS IS" BASIS,
WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
See the License for the specific language governing permissions and
limitations under the License.
*/


#ifndef MCPRO_H
#define MCPRO_H


//
// Asm functions
//

extern int MemCardPro_Ping(int port01);
extern int MemCardPro_SendGameID(int port01, int maxLen255, char *gameID);

extern int MemCardPro_NextCH(int port01);
extern int MemCardPro_PrevCH(int port01);
extern int MemCardPro_NextDIR(int port01);
extern int MemCardPro_PrevDIR(int port01);

// Not a hard and fast rule, but here as a reminder that
// there should be a decent delay between 
// e.g. back to back Ping() and SendGameID() commands
// Ideally a frame, but at least a few ms.
extern int MemcardPro_InterCommandDelay();

//
// Errors:
//

#define MCPRO_0_NO_ERROR
#define MCPRO_1_BUS_SELECT_FAIL
// e.g no ping response, failed to change channel, etc.
#define MCPRO_2_OPERATION_FAILED
#define MCPRO_3_RESERVE_FAIL
#define MCPRO_4_STRING_LENGTH_OR_SUCCESS_FAIL
#define MCPRO_5_DATA_TRANSMISSION_FAIL

#define MCPRO_PORT_0 0
#define MCPRO_PORT_1 1

#endif /* MCPRO_H */
