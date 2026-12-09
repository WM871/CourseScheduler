# 2. CSP 数学模型

## 2.1 问题类型

Constraint Satisfaction Problem (CSP)

## 2.2 Variables

每门课程对应一个安排变量：

X_i = (S_i, R_i)

## 2.3 Domains

每门课程的候选域：

D_i = {(s,r) | 满足教师时间和教室容量要求}

## 2.4 Constraints

记录教师、班级、教室、时间和容量约束。

## 2.5 目标

寻找满足所有硬约束的完整课表。
如果任务书没有要求软约束优化，则不额外引入优化目标。