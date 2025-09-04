set pagination off
set confirm off
set disassemble-next-line on

set $lastcs = -1

define hook-stop
  if $cs == 8 || $cs == 35
    if $lastcs != 8 && $lastcs != 35
      set architecture i386
    end
    x/i $pc
  else
    if $lastcs == -1 || $lastcs == 8 || $lastcs == 35
      set architecture i8086
    end
    printf "[%4x:%4x] ", $cs, $eip
    x/i $cs*16+$eip
  end
  set $lastcs = $cs
end

echo + target remote localhost:1234\n
target remote localhost:1234

echo + symbol-file boot/kfs\n
symbol-file boot/kfs

# For this kernel we run in 32-bit mode after GRUB
set architecture i386
