; ModuleID = 'test/ir/actual_out/actual_out9.ll'
source_filename = "test/ir/actual_out/actual_out9.ll"

define i32 @main() {
entry:
  %a = alloca i32, align 4
  %calltmp = call i32 @first()
  store i32 %calltmp, ptr %a, align 4
  %b = alloca i32, align 4
  %calltmp1 = call i32 @second()
  store i32 %calltmp1, ptr %b, align 4
  %c = alloca i32, align 4
  %calltmp2 = call i32 @third()
  store i32 %calltmp2, ptr %c, align 4
  %d = alloca i32, align 4
  %load_var = load i32, ptr %a, align 4
  %load_var3 = load i32, ptr %b, align 4
  %sum = add i32 %load_var, %load_var3
  store i32 %sum, ptr %d, align 4
  %load_var4 = load i32, ptr %d, align 4
  %load_var5 = load i32, ptr %c, align 4
  %sum6 = add i32 %load_var4, %load_var5
  ret i32 %sum6
}

define i32 @first() {
entry:
  ret i32 1
}

define i32 @second() {
entry:
  %x = alloca i32, align 4
  store i32 2, ptr %x, align 4
  %load_var = load i32, ptr %x, align 4
  ret i32 %load_var
}

define i32 @third() {
entry:
  %x = alloca i32, align 4
  store i32 3, ptr %x, align 4
  %load_var = load i32, ptr %x, align 4
  ret i32 %load_var
}
