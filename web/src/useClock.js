import { onUnmounted, ref } from 'vue'

// 服务和浏览器都运行在本机, 使用相同的本地时间格式判断预约和签到窗口.
function localTime() {
  const d = new Date()
  const two = n => String(n).padStart(2, '0')
  return d.getFullYear() + '-' + two(d.getMonth() + 1) + '-' + two(d.getDate()) +
    ' ' + two(d.getHours()) + ':' + two(d.getMinutes()) + ':' + two(d.getSeconds())
}

export function useClock() {
  const now = ref(localTime())
  const timer = setInterval(() => { now.value = localTime() }, 1000)
  onUnmounted(() => clearInterval(timer))
  return now
}
