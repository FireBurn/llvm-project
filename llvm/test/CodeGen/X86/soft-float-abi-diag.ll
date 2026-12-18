; RUN: not llc -mtriple=x86_64-unknown-none < %s 2>&1 | FileCheck %s

; Values that only fit in x87 or vector registers, and calling conventions
; built around them, cannot follow the soft float ABI.

; CHECK: error: {{.*}} in function ret_f80 {{.*}}: x86_fp80 cannot be passed or returned under a soft float ABI
define x86_fp80 @ret_f80(x86_fp80 %a) #0 {
  ret x86_fp80 %a
}

declare void @take_f80(x86_fp80)

; CHECK: error: {{.*}} in function call_f80 {{.*}}: x86_fp80 cannot be passed or returned under a soft float ABI
define void @call_f80() #0 {
  call void @take_f80(x86_fp80 0xK3FFF8000000000000000)
  ret void
}

; CHECK: error: {{.*}} in function vectorcall {{.*}}: this calling convention is not supported under a soft float ABI
define x86_vectorcallcc double @vectorcall(double %x) #0 {
  ret double %x
}

; CHECK: error: {{.*}} in function ocl {{.*}}: this calling convention is not supported under a soft float ABI
define intel_ocl_bicc <8 x float> @ocl(<8 x float> %x) #0 {
  ret <8 x float> %x
}

attributes #0 = { nounwind "target-features"="+avx2,+x87" }

!llvm.module.flags = !{!0}
!0 = !{i32 1, !"float-abi", !"soft"}
