## Bounded Queue

## bounded queue 问题

#### 1 实现使用了一个condition_variable, 
一个cv的问题是多生产者 多消费者,进行唤醒时,并不确保cv一定唤醒的是消费者

修复: 拆成 not_full_ 和 not_empty_ 两个条件变量；未改用 notify_all，后者会带来惊群，唤醒的线程大多白醒一次。


#### 问题2 ,在锁的控制范围中包含了cv的notify

```
// 
{
    lock
    ...
    cv.notify
}
```

可能多出一次唤醒和一次上下文切换，取决于调度和实现。glibc 2.25 之后没有 wait morphing（把等待线程直接转到互斥锁等待队列的优化）。
要写明：这只影响性能，不影响正确性。

#### 问题3  optional变量使用

- 在对值统计过程中,while变量使用了pop值直接进行条件判断,而0作为合法值,被当作非法数值使用导致直接false 退出
- 使用optional 变量替代后,while会默认使用optional.has_value 替换条件判断, 但 由于开始使用了默认变量声明,没有返回std::nullopt,导致默认值被误用


