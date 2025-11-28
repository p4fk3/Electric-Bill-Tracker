// app.js - Shared logic for Electricity Bill Tracker

const EBT_STORAGE_KEY = 'ebt_data_v1';

window.ebt = {
  data: {
    readings: [], // {date, units, type, estimated}
    windowSize: 5,
    peakRate: 12,
    offPeakRate: 7.5,
    slabLimit: 100,
    monthPaid: {}, // { 'YYYY-MM': true/false }
    paymentHistory: {}, // { 'YYYY-MM': {amount, date} }
  },
  save() {
    localStorage.setItem(EBT_STORAGE_KEY, JSON.stringify(this.data));
  },
  load() {
    const raw = localStorage.getItem(EBT_STORAGE_KEY);
    if (raw) {
      try {
        this.data = JSON.parse(raw);
      } catch (e) {
        // ignore
      }
    }
  },
  addReading(reading) {
    this.data.readings.push(reading);
    this.data.readings.sort((a, b) => a.date.localeCompare(b.date));
    this.save();
  },
  setWindowSize(size) {
    this.data.windowSize = size;
    this.save();
  },
  setRates(peak, offPeak, slab) {
    this.data.peakRate = peak;
    this.data.offPeakRate = offPeak;
    this.data.slabLimit = slab;
    this.save();
  },
  markMonthPaid(month, amount, date) {
    this.data.monthPaid[month] = true;
    this.data.paymentHistory[month] = { amount, date };
    this.save();
  },
  markMonthUnpaid(month) {
    this.data.monthPaid[month] = false;
    delete this.data.paymentHistory[month];
    this.save();
  },
  getMonth(date) {
    return date.slice(0, 7);
  },
  getMonthlyUsage() {
    const usage = {};
    this.data.readings.forEach(r => {
      const m = this.getMonth(r.date);
      usage[m] = (usage[m] || 0) + Number(r.units);
    });
    return usage;
  },
  getMonthlyBills() {
    const bills = {};
    const months = {};
    this.data.readings.forEach(r => {
      const m = this.getMonth(r.date);
      if (!months[m]) months[m] = [];
      months[m].push(r);
    });
    Object.keys(months).forEach(m => {
      bills[m] = this.calculateBillForReadings(months[m]);
    });
    return bills;
  },
  calculateBillForReadings(readingsArr) {
    let peakUnits = 0, offPeakUnits = 0;
    readingsArr.forEach(r => {
      if (r.type === 'peak') peakUnits += Number(r.units);
      else offPeakUnits += Number(r.units);
    });
    return peakUnits * this.data.peakRate + offPeakUnits * this.data.offPeakRate;
  },
  formatMoney(val) {
    return '₹' + Number(val).toFixed(2);
  },
  exportPaymentsCSV() {
    const usage = this.getMonthlyUsage();
    const bills = this.getMonthlyBills();
    let csv = 'month,usage,bill,paid,payment_date,payment_amount\n';
    Object.keys(usage).sort().forEach(month => {
      const paid = this.data.monthPaid[month] ? 'Yes' : 'No';
      const hist = this.data.paymentHistory[month] || {};
      csv += `${month},${usage[month]},${bills[month]},${paid},${hist.date || ''},${hist.amount || ''}\n`;
    });
    return csv;
  },
  importPaymentsCSV(csv) {
    // Not implemented yet
  },
  highlightNav() {
    const path = window.location.pathname.split('/').pop();
    document.querySelectorAll('nav a').forEach(a => {
      if (a.getAttribute('href') === path) a.classList.add('active');
      else a.classList.remove('active');
    });
  }
};

window.ebt.load();
window.addEventListener('DOMContentLoaded', () => {
  if (document.querySelector('nav')) window.ebt.highlightNav();
}); 