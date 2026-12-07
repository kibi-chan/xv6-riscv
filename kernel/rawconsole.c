#include <stdarg.h>

#include "types.h"
#include "param.h"
#include "spinlock.h"
#include "sleeplock.h"
#include "fs.h"
#include "file.h"
#include "memlayout.h"
#include "riscv.h"
#include "defs.h"
#include "proc.h"

#define BACKSPACE 0x100       // erase the last output character
#define C(x)      ((x) - '@') // Control-x

void
rawconsputc(int c)
{
  if (c == BACKSPACE) {
    // if the user typed backspace, overwrite with a space.
    uartputc_sync('\b');
    uartputc_sync(' ');
    uartputc_sync('\b');
  } else {
    uartputc_sync(c);
  }
}

struct {
  struct spinlock lock;

  // input circular buffer
#define INPUT_BUF_SIZE 128
  char buf[INPUT_BUF_SIZE];
  uint r; // Read index
  uint w; // Write index
} rawcons;

int
rawconsolewrite(int user_src, uint64 src, int n)
{
  char buf[32]; // move batches from user space to uart.
  int i = 0;

  while (i < n) {
    int nn = sizeof(buf);
    if (nn > n - i)
      nn = n - i;
    if (either_copyin(buf, user_src, src + i, nn) == -1)
      break;
    uartwrite(buf, nn);
    i += nn;
  }

  return i;
}

int
rawconsoleread(int user_dst, uint64 dst, int n)
{
  uint target;
  int c;
  char cbuf;

  target = n;
  acquire(&rawcons.lock);

  while (n > 0) {
    // wait until interrupt handler has put some
    // input into cons.buffer.
    while (rawcons.r == rawcons.w) {
      if (killed(myproc())) {
        release(&rawcons.lock);
        return -1;
      }
      sleep_prepare(&rawcons.r);
      release(&rawcons.lock);
      sleep();
      acquire(&rawcons.lock);
    }

    c = rawcons.buf[rawcons.r++ % INPUT_BUF_SIZE];

    if (c == C('D')) { // end-of-file
      if (n < target) {
        // Save ^D for next time, to make sure
        // caller gets a 0-byte result.
        rawcons.r--;
      }
      break;
    }

    // copy the input byte to the user-space buffer.
    cbuf = c;
    if (either_copyout(user_dst, dst, &cbuf, 1) == -1)
      break;

    dst++;
    --n;

    break; // GPT-6 ①
  }

  release(&rawcons.lock);

  return target - n;
}

void
rawconsole_reset(void) // GPT-6 ⑤
{
  acquire(&rawcons.lock);
  rawcons.r = 0;
  rawcons.w = 0;
  release(&rawcons.lock);
}

void
rawconsoleintr(int c)
{
  acquire(&rawcons.lock);

  switch(c) {
    case C('P'): // Print process list.
    procdump();
    break;

    case C('U'): // Kill line. GPT-6 ②
    while (rawcons.w != rawcons.r &&
           rawcons.buf[(rawcons.w - 1) % INPUT_BUF_SIZE] != '\n') {
      rawcons.w--;
      rawconsputc(BACKSPACE);
    }
    break;

    case C('H'): // Backspace

    case '\x7f': // Delete key
    if (rawcons.w != rawcons.r) {
      rawcons.w--;
      rawconsputc(BACKSPACE);
    }
    break;

    default:
    if (c != 0 && rawcons.w - rawcons.r < INPUT_BUF_SIZE) {
      c = (c == '\r') ? '\n' : c;

      // echo back to the user.
      rawconsputc(c);

      // store for consumption by consoleread().
      rawcons.buf[rawcons.w++ % INPUT_BUF_SIZE] = c;
      wakeup(&rawcons.r);
    }
  }

  release(&rawcons.lock); // GPT-6 ②
}

void
rawconsoleinit(void)
{
  initlock(&rawcons.lock, "rawcons");

  // GPT-6 ③

  // connect read and write system calls
  // to consoleread and consolewrite.
  devsw[RAWCONSOLE].read = rawconsoleread;
  devsw[RAWCONSOLE].write = rawconsolewrite;
}
