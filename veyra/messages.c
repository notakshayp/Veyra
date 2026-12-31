// Every way the engine calls a Cocoa object has a name of its own here, and all
// of them go straight on to objc_msgSend. Blood 0.0.19 keeps one signature for
// each symbol, and which one it keeps can differ from machine to machine: a
// build on a small Mac read an object's address from a floating point register
// and crashed before the first window.
#define SEND(name) __asm__(".text\n.p2align 2\n.globl _" #name "\n_" #name ": b _objc_msgSend\n");
SEND(veyra_msg_viewport)
SEND(veyra_msg_scissor)
SEND(veyra_msg_tint)
SEND(veyra_msg_draw)
SEND(veyra_msg_indexed)
SEND(veyra_msg_read_back)
