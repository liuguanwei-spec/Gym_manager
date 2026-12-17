<script setup>
import {
  ElAlert, ElButton, ElCard, ElDialog, ElForm, ElFormItem, ElInput, ElInputNumber, ElTabPane,
  ElTable, ElTableColumn, ElTabs, ElText
} from 'element-plus'
import { computed, ref } from 'vue'
import { useRoute } from 'vue-router'
import { api, options, yuan } from '../api'
import { useAction, useData } from '../useData'
import SearchSelect from '../components/SearchSelect.vue'

const route = useRoute()
const card = ref(route.query.memberId || '')
const tabs = { purchases: '购课记录', recharges: '充值记录', credits: '剩余课时' }
const tab = ref('purchases')
const { data, load, loading, error } = useData(async () => {
  const [members, courses, purchases, recharges, credits] = await Promise.all([
    options.members(), options.courses(), api.get('/purchases'), api.get('/recharges'), api.get('/credits')
  ])
  return { members, courses, purchases, recharges, credits }
})
const { saving, submit } = useAction(load)
const records = computed(() => (data.value[tab.value] || []).filter(r => !card.value || r.memberId === card.value))
const member = computed(() => data.value.members?.find(o => o.value === card.value)?.raw)
const visible = ref(false)
const buying = ref(false)
const amount = ref('')
const units = ref(1)
const courseNum = ref('')
const course = computed(() => data.value.courses?.find(o => o.value === courseNum.value)?.raw)
const total = computed(() => {
  if (!course.value || !member.value || !units.value) return 0
  const cents = Math.round(course.value.price * 100)
  return Math.round(cents * units.value * member.value.percent / 100) / 100
})

function open(purchase) {
  buying.value = purchase
  amount.value = ''
  units.value = 1
  courseNum.value = ''
  visible.value = true
}

function save() {
  submit(async () => {
    const result = buying.value
      ? await api.post('/purchases', { memberId: card.value, courseNum: courseNum.value, units: units.value })
      : await api.post('/members/' + encodeURIComponent(card.value) + '/recharge', { amount: amount.value })
    visible.value = false
    tab.value = buying.value ? 'purchases' : 'recharges'
    return (buying.value ? '购课成功，实付 ' + yuan(result.paid) : '充值成功') + '，余额 ' + yuan(result.balance)
  })
}
</script>

<template>
  <el-card shadow="never" v-loading="loading">
    <template #header>
      <div class="toolbar">
        <div class="toolbar-actions">
          <SearchSelect v-model="card" :items="data.members" clearable placeholder="全部会员 · 姓名或卡号" style="width:240px" />
          <span v-if="member">{{ member.typeName }} · 余额 <strong>{{ yuan(member.balance) }}</strong></span>
        </div>
        <div class="toolbar-actions">
          <el-button type="primary" plain icon="Wallet" @click="open(false)">账户充值</el-button>
          <el-button type="primary" icon="ShoppingCart" @click="open(true)">购买课程</el-button>
        </div>
      </div>
    </template>
    <el-alert v-if="error" type="error" :title="error" />
    <el-tabs v-model="tab">
      <el-tab-pane v-for="(label, key) in tabs" :key="key" :label="label" :name="key" />
    </el-tabs>
    <el-table :key="tab" :data="records" border stripe empty-text="暂无记录">
      <el-table-column v-if="tab !== 'credits'" prop="created" label="交易时间" width="178" />
      <el-table-column prop="memberId" label="卡号" min-width="180" />
      <el-table-column prop="memberName" label="会员" min-width="100" />
      <el-table-column v-if="tab !== 'recharges'" prop="courseName" label="课程" min-width="130">
        <template #default="{row}">{{ row.courseName }}（{{ row.courseNum }}）</template>
      </el-table-column>
      <template v-if="tab === 'purchases'">
        <el-table-column label="单价" min-width="105"><template #default="{row}">{{ yuan(row.price) }}</template></el-table-column>
        <el-table-column prop="units" label="课时" />
        <el-table-column label="实付比例" width="95"><template #default="{row}">{{ row.percent }}%</template></el-table-column>
        <el-table-column label="实付金额" min-width="180"><template #default="{row}">{{ yuan(row.total) }}</template></el-table-column>
      </template>
      <el-table-column v-else-if="tab === 'recharges'" label="充值金额">
        <template #default="{row}">{{ yuan(row.amount) }}</template>
      </el-table-column>
      <template v-else>
        <el-table-column prop="purchased" label="已购" />
        <el-table-column prop="attended" label="已核销" />
        <el-table-column prop="remaining" label="剩余" />
        <el-table-column prop="reserved" label="待签到" />
        <el-table-column prop="available" label="可预约" />
      </template>
    </el-table>
  </el-card>

  <el-dialog v-model="visible" :title="buying ? '购买课程' : '账户充值'" width="480px" :close-on-click-modal="false">
    <el-form label-width="96px" @submit.prevent>
      <el-form-item label="会员" required>
        <SearchSelect v-model="card" :items="data.members" placeholder="选择会员" no-data-text="请先注册会员" />
        <div class="hint" v-if="member">余额 {{ yuan(member.balance) }} · {{ member.typeName }} · 实付 {{ member.percent }}%</div>
      </el-form-item>
      <template v-if="buying">
        <el-form-item label="课程" required>
          <SearchSelect v-model="courseNum" :items="data.courses" placeholder="选择课程" no-data-text="请先添加课程" />
        </el-form-item>
        <el-form-item label="购买课时" required>
          <el-input-number v-model="units" :min="1" :max="10000" :precision="0" />
        </el-form-item>
        <el-form-item v-if="member && course" label="预计实付">
          <strong>{{ yuan(total) }}</strong>
          <el-text v-if="total > member.balance" type="danger">　余额不足，请先充值</el-text>
        </el-form-item>
      </template>
      <el-form-item v-else label="充值金额" required>
        <el-input v-model="amount" placeholder="最多两位小数" inputmode="decimal"><template #append>元</template></el-input>
      </el-form-item>
    </el-form>
    <template #footer>
      <el-button @click="visible = false">取消</el-button>
      <el-button type="primary" :loading="saving" :disabled="!member || (buying ? !course || !units || total > member.balance : !amount)"
                 @click="save">{{ buying ? '确认购课' : '确认充值' }}</el-button>
    </template>
  </el-dialog>
</template>
