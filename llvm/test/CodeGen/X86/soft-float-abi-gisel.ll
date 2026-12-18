; RUN: llc -mtriple=x86_64-unknown-none -O0 -global-isel -global-isel-abort=2 < %s 2>&1 | FileCheck %s

; GlobalISel does not implement the soft float ABI, so it hands every function
; back to SelectionDAG instead of passing values in FP registers.

; CHECK: warning: Instruction selection used fallback path for add_f32
define float @add_f32(float %a, float %b) nounwind {
  %r = fadd float %a, %b
  ret float %r
}

declare void @take(float)

; CHECK: warning: Instruction selection used fallback path for call_f32
define void @call_f32(float %a) nounwind {
  call void @take(float %a)
  ret void
}

!llvm.module.flags = !{!0}
!0 = !{i32 1, !"float-abi", !"soft"}
