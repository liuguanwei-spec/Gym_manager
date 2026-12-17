import { ref, onMounted } from 'vue'
import { ElMessage, ElMessageBox } from 'element-plus'

export function useData(fetchData, initial = {}) {
  const data = ref(initial)
  const loading = ref(false)
  const error = ref('')
  let version = 0
  async function load() {
    const current = ++version
    loading.value = true
    error.value = ''
    try {
      const result = await fetchData()
      if (current === version) data.value = result
    } catch (e) {
      if (current === version) error.value = e.message
    } finally {
      if (current === version) loading.value = false
    }
  }
  onMounted(load)
  return { data, loading, error, load }
}

export function useAction(load) {
  const saving = ref(false)
  async function submit(action, confirm) {
    if (saving.value) return
    saving.value = true
    try {
      if (confirm) await ElMessageBox.confirm(confirm, '操作确认', {
        confirmButtonText: '确定', cancelButtonText: '取消', type: 'warning'
      })
      ElMessage.success(await action())
      await load()
    } catch (e) {
      if (e instanceof Error) ElMessage.error(e.message)
    } finally {
      saving.value = false
    }
  }
  return { saving, submit }
}
