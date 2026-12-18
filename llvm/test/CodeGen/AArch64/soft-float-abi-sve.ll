; RUN: not llc -mtriple=aarch64-none-elf < %s 2>&1 | FileCheck %s

; Scalable types only fit in SVE registers, and the vector calling conventions
; are built around FP registers, so a soft float ABI cannot use either. Each
; function is diagnosed once.

; CHECK: error: {{.*}} in function arg {{.*}}: scalable types cannot be passed or returned under a soft float ABI
define void @arg(<vscale x 4 x i32> %a) #0 {
  ret void
}

; CHECK: error: {{.*}} in function ret {{.*}}: scalable types cannot be passed or returned under a soft float ABI
define <vscale x 4 x i32> @ret() #0 {
  ret <vscale x 4 x i32> zeroinitializer
}

declare void @take(<vscale x 4 x i32>)

; CHECK: error: {{.*}} in function call {{.*}}: scalable types cannot be passed or returned under a soft float ABI
define void @call() #0 {
  call void @take(<vscale x 4 x i32> zeroinitializer)
  ret void
}

declare void @variadic(i32, ...)

; CHECK: error: {{.*}} in function call_variadic {{.*}}: scalable types cannot be passed or returned under a soft float ABI
define void @call_variadic() #0 {
  call void (i32, ...) @variadic(i32 1, <vscale x 4 x i32> zeroinitializer)
  ret void
}

; CHECK: error: {{.*}} in function svcount {{.*}}: scalable types cannot be passed or returned under a soft float ABI
define void @svcount(target("aarch64.svcount") %c) #1 {
  ret void
}

; CHECK: error: {{.*}} in function vector_pcs {{.*}}: this calling convention is not supported under a soft float ABI
define aarch64_vector_pcs <4 x float> @vector_pcs(<4 x float> %x) #0 {
  ret <4 x float> %x
}

; CHECK: error: {{.*}} in function sve_vector_pcs {{.*}}: this calling convention is not supported under a soft float ABI
; CHECK-NOT: error
define aarch64_sve_vector_pcs void @sve_vector_pcs() #0 {
  ret void
}

attributes #0 = { "target-features"="+sve" }
attributes #1 = { "target-features"="+sve2p1" }

!llvm.module.flags = !{!0}
!0 = !{i32 1, !"float-abi", !"soft"}
