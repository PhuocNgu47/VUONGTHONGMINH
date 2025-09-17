// ============================================================================
// GOOGLE APPS SCRIPT HOÀN CHỈNH CHO ESP32 VÀ GOOGLE SHEETS
// ============================================================================

// ============================================================================
// HÀM XỬ LÝ WEB APP (BẮT BUỘC)
// ============================================================================

function doGet(e) {
  try {
    // Xử lý các tham số URL
    const action = e.parameter.action || 'overview';
    
    switch (action) {
      case 'calculate':
        return runAllCalculations();
      case 'garden':
        return calculateGardenOnly();
      case 'rfid':
        return calculateRFIDOnly();
      case 'overview':
      default:
        return getOverviewData();
    }
  } catch (error) {
    return ContentService
      .createTextOutput(JSON.stringify({
        result: 'error',
        message: 'Lỗi xử lý yêu cầu: ' + error.toString(),
        timestamp: new Date().toLocaleString('vi-VN')
      }))
      .setMimeType(ContentService.MimeType.JSON);
  }
}

function doPost(e) {
  try {
    console.log('📥 Received POST request');
    console.log('Parameters:', e.parameter);
    console.log('Post data:', e.postData);
    
    // Xử lý dữ liệu từ ESP32 (form data) - ƯU TIÊN
    if (e.parameter && Object.keys(e.parameter).length > 0) {
      console.log('📝 Processing form data from ESP32');
      return handleFormData(e.parameter);
    }
    
    // Xử lý dữ liệu JSON từ ESP32 (nếu có)
    if (e.postData && e.postData.contents) {
      try {
        const data = JSON.parse(e.postData.contents);
        console.log('📝 Processing JSON data from ESP32');
        return handleJSONData(data);
      } catch (jsonError) {
        console.log('⚠️ Not JSON data, trying form data...');
        if (e.parameter && Object.keys(e.parameter).length > 0) {
          return handleFormData(e.parameter);
        }
      }
    }
    
    return ContentService
      .createTextOutput(JSON.stringify({
        result: 'error',
        message: 'Không có dữ liệu để xử lý'
      }))
      .setMimeType(ContentService.MimeType.JSON);
      
  } catch (error) {
    console.error('❌ Lỗi doPost:', error);
    return ContentService
      .createTextOutput(JSON.stringify({
        result: 'error',
        message: 'Lỗi xử lý POST: ' + error.toString()
      }))
      .setMimeType(ContentService.MimeType.JSON);
  }
}

// ============================================================================
// XỬ LÝ DỮ LIỆU TỪ ESP32
// ============================================================================

function handleFormData(params) {
  try {
    console.log('📝 Processing form data:', params);
    
    // Kiểm tra loại dữ liệu
    if (params.ngay || params.do_am_dat || params.so_lan_tuoi) {
      // Dữ liệu Garden Data
      return handleGardenData(params);
    } else if (params.rfidEvents) {
      // Dữ liệu RFID Events
      return handleRFIDData(params);
    } else {
      return ContentService
        .createTextOutput(JSON.stringify({
          result: 'error',
          message: 'Không xác định được loại dữ liệu'
        }))
        .setMimeType(ContentService.MimeType.JSON);
    }
  } catch (error) {
    console.error('❌ Lỗi xử lý form data:', error);
    return ContentService
      .createTextOutput(JSON.stringify({
        result: 'error',
        message: 'Lỗi xử lý form data: ' + error.toString()
      }))
      .setMimeType(ContentService.MimeType.JSON);
  }
}

function handleJSONData(data) {
  try {
    console.log('📝 Processing JSON data:', data);
    
    if (data.action === 'calculate') {
      return runAllCalculations();
    } else {
      return ContentService
        .createTextOutput(JSON.stringify({
          result: 'error',
          message: 'Hành động không được hỗ trợ'
        }))
        .setMimeType(ContentService.MimeType.JSON);
    }
  } catch (error) {
    console.error('❌ Lỗi xử lý JSON data:', error);
    return ContentService
      .createTextOutput(JSON.stringify({
        result: 'error',
        message: 'Lỗi xử lý JSON data: ' + error.toString()
      }))
      .setMimeType(ContentService.MimeType.JSON);
  }
}

// ============================================================================
// XỬ LÝ DỮ LIỆU GARDEN DATA
// ============================================================================

function handleGardenData(params) {
  try {
    console.log('🌱 Processing Garden Data:', params);
    
    const spreadsheet = SpreadsheetApp.getActiveSpreadsheet();
    let gardenSheet = spreadsheet.getSheetByName('Garden Data');
    
    // Tạo sheet nếu chưa có
    if (!gardenSheet) {
      gardenSheet = createGardenDataSheet(spreadsheet);
    }
    
    // Ghi dữ liệu mới
    // Format ngày giờ đúng định dạng Việt Nam
    let formattedDate = params.ngay || new Date().toLocaleString('vi-VN');
    if (formattedDate.includes('/')) {
      // Đã đúng format DD/MM/YYYY
    } else {
      // Chuyển đổi từ format khác sang DD/MM/YYYY
      const date = new Date(formattedDate);
      formattedDate = date.toLocaleDateString('vi-VN') + ' ' + date.toLocaleTimeString('vi-VN');
    }
    
    // Tạo giờ tưới ngẫu nhiên dựa trên số lần tưới
    const soLanTuoi = parseInt(params.so_lan_tuoi) || 0;
    let gioTuoi = '';
    if (soLanTuoi > 0) {
      const gioTuoiArray = [];
      for (let i = 0; i < soLanTuoi; i++) {
        const gio = Math.floor(Math.random() * 12) + 6; // 6h-17h
        const phut = Math.floor(Math.random() * 60);
        gioTuoiArray.push(`${gio.toString().padStart(2, '0')}:${phut.toString().padStart(2, '0')}`);
      }
    } else {
    }
    
    const rowData = [
      formattedDate,
      parseFloat(params.do_am_dat) || 0,
      soLanTuoi,
      parseInt(params.so_lan_mo_cua) || 0,
      parseFloat(params.nhiet_do) || 0,
      parseFloat(params.do_am_khong_khi) || 0,
      parseInt(params.diem_suc_khoe_cay) || 0,
      params.khuyen_nghi || 'No Recommendations'
    ];
    
    gardenSheet.appendRow(rowData);
    
    // Tự động tính toán
    calculateGardenDataDirectly(spreadsheet);
    
    console.log('✅ Garden Data saved and calculated');
    
    return ContentService
      .createTextOutput(JSON.stringify({
        result: 'success',
        message: 'Garden Data đã được lưu và tính toán!',
        timestamp: new Date().toLocaleString('vi-VN')
      }))
      .setMimeType(ContentService.MimeType.JSON);
      
  } catch (error) {
    console.error('❌ Lỗi xử lý Garden Data:', error);
    return ContentService
      .createTextOutput(JSON.stringify({
        result: 'error',
        message: 'Lỗi xử lý Garden Data: ' + error.toString()
      }))
      .setMimeType(ContentService.MimeType.JSON);
  }
}

// ============================================================================
// XỬ LÝ DỮ LIỆU RFID EVENTS
// ============================================================================

function handleRFIDData(params) {
  try {
    console.log('🔑 Processing RFID Data:', params);
    
    const spreadsheet = SpreadsheetApp.getActiveSpreadsheet();
    let rfidSheet = spreadsheet.getSheetByName('RFID Events');
    
    // Tạo sheet nếu chưa có
    if (!rfidSheet) {
      rfidSheet = createRFIDEventsSheet(spreadsheet);
    }
    
    // Xử lý rfidEvents
    let events = [];
    if (params.rfidEvents) {
      try {
        events = JSON.parse(params.rfidEvents);
      } catch (parseError) {
        console.log('⚠️ rfidEvents không phải JSON, tạo event đơn giản');
        events = [{
          timestamp: new Date().toLocaleString('vi-VN'),
          userName: params.userName || 'Unknown',
          userRole: params.userRole || 'User',
          action: params.action || 'Unknown',
          cardUID: params.cardUID || 'Unknown'
        }];
      }
    }
    
    // Ghi từng event
    events.forEach(event => {
      const timestamp = event.timestamp || new Date().toLocaleString('vi-VN');
      const dateOnly = timestamp.split(' ')[0]; // Lấy phần ngày
      
      const rowData = [
        timestamp,
        event.userName || 'Unknown',
        event.userRole || 'User',
        event.action || 'Unknown',
        event.cardUID || 'Unknown',
        'Thành công',
        dateOnly
      ];
      rfidSheet.appendRow(rowData);
    });
    
    // Thêm màu sắc cho các trạng thái
    addRFIDStatusFormatting(rfidSheet);
    
    // Tự động tính toán
    calculateRFIDEventsDirectly(spreadsheet);
    
    console.log('✅ RFID Events saved and calculated');
    
    return ContentService
      .createTextOutput(JSON.stringify({
        result: 'success',
        message: `Đã lưu ${events.length} sự kiện RFID và tính toán!`,
        timestamp: new Date().toLocaleString('vi-VN')
      }))
      .setMimeType(ContentService.MimeType.JSON);
      
  } catch (error) {
    console.error('❌ Lỗi xử lý RFID Data:', error);
    return ContentService
      .createTextOutput(JSON.stringify({
        result: 'error',
        message: 'Lỗi xử lý RFID Data: ' + error.toString()
      }))
      .setMimeType(ContentService.MimeType.JSON);
  }
}

// ============================================================================
// TẠO SHEETS TỰ ĐỘNG
// ============================================================================

function createGardenDataSheet(spreadsheet) {
  const gardenSheet = spreadsheet.insertSheet('Garden Data');
  
  // Headers with emojis
  const headers = [
    '📅 Ngày',
    '💧 Độ Ẩm Đất (%)',
    '🚿 Số Lần Tưới',
    '⏰ Giờ Tưới',
    '🚪 Số Lần Mở Cửa',
    '🌡️ Nhiệt Độ (°C)',
    '💨 Độ Ẩm Không Khí (%)',
    '🌱 Điểm Sức Khỏe Cây',
    '💡 Khuyến Nghị'
  ];
  
  gardenSheet.getRange(1, 1, 1, headers.length).setValues([headers]);
  
  // Format headers with beautiful colors
  const headerRange = gardenSheet.getRange(1, 1, 1, headers.length);
  headerRange.setBackground('#2E7D32'); // Dark green
  headerRange.setFontColor('white');
  headerRange.setFontWeight('bold');
  headerRange.setFontSize(12);
  headerRange.setBorder(true, true, true, true, true, true, '#1B5E20', 'SOLID_MEDIUM');
  headerRange.setHorizontalAlignment('center');
  headerRange.setVerticalAlignment('middle');
  
  // Set column widths
  gardenSheet.setColumnWidth(1, 120); // Ngày
  gardenSheet.setColumnWidth(2, 130); // Độ Ẩm Đất
  gardenSheet.setColumnWidth(3, 110); // Số Lần Tưới
  gardenSheet.setColumnWidth(4, 130); // Số Lần Mở Cửa
  gardenSheet.setColumnWidth(5, 110); // Nhiệt Độ
  gardenSheet.setColumnWidth(6, 150); // Độ Ẩm Không Khí
  gardenSheet.setColumnWidth(7, 150); // Điểm Sức Khỏe Cây
  gardenSheet.setColumnWidth(8, 180); // Khuyến Nghị
  
  // Add title
  const titleRange = gardenSheet.getRange(1, 1, 1, headers.length);
  titleRange.merge();
  titleRange.setValue('🌿 DỮ LIỆU VƯỜN THÔNG MINH 🌿');
  titleRange.setBackground('#1B5E20');
  titleRange.setFontColor('white');
  titleRange.setFontWeight('bold');
  titleRange.setFontSize(16);
  titleRange.setHorizontalAlignment('center');
  titleRange.setVerticalAlignment('middle');
  gardenSheet.setRowHeight(1, 40);
  
  // Add headers row
  gardenSheet.getRange(2, 1, 1, headers.length).setValues([headers]);
  
  // Add analytics headers
  const analyticsHeaders = [
    '📊 PHÂN TÍCH VƯỜN 📊',
    '💧 Trung bình độ ẩm (%)',
    '🚿 Tổng lần tưới',
    '⏰ Giờ tưới TB',
    '🚪 Tổng lần mở cửa',
    '🌡️ Nhiệt độ TB (°C)',
    '💨 Độ ẩm TB (%)',
    '🌱 Sức khỏe TB',
    '💡 Khuyến nghị'
  ];
  
  gardenSheet.getRange(2, 10, 1, analyticsHeaders.length).setValues([analyticsHeaders]);
  
  // Format analytics headers
  const analyticsHeaderRange = gardenSheet.getRange(2, 10, 1, analyticsHeaders.length);
  analyticsHeaderRange.setBackground('#FF6F00');
  analyticsHeaderRange.setFontColor('white');
  analyticsHeaderRange.setFontWeight('bold');
  analyticsHeaderRange.setFontSize(11);
  analyticsHeaderRange.setBorder(true, true, true, true, true, true, '#E65100', 'SOLID_MEDIUM');
  analyticsHeaderRange.setHorizontalAlignment('center');
  analyticsHeaderRange.setVerticalAlignment('middle');
  
  console.log('✅ Garden Data sheet created with beautiful interface');
  return gardenSheet;
}

function createRFIDEventsSheet(spreadsheet) {
  const rfidSheet = spreadsheet.insertSheet('RFID Events');
  
  // Headers with emojis
  const headers = [
    '🕐 Thời Gian',
    '👤 Tên Người',
    '🎭 Vai Trò',
    '⚡ Hành Động',
    '💳 UID Thẻ',
    '✅ Trạng Thái',
    '📅 Ngày Ra Vào'
  ];
  
  rfidSheet.getRange(1, 1, 1, headers.length).setValues([headers]);
  
  // Format headers with beautiful colors
  const headerRange = rfidSheet.getRange(1, 1, 1, headers.length);
  headerRange.setBackground('#E65100'); // Dark orange
  headerRange.setFontColor('white');
  headerRange.setFontWeight('bold');
  headerRange.setFontSize(12);
  headerRange.setBorder(true, true, true, true, true, true, '#BF360C', 'SOLID_MEDIUM');
  headerRange.setHorizontalAlignment('center');
  headerRange.setVerticalAlignment('middle');
  
  // Set column widths
  rfidSheet.setColumnWidth(1, 140); // Thời Gian
  rfidSheet.setColumnWidth(2, 130); // Tên Người
  rfidSheet.setColumnWidth(3, 100); // Vai Trò
  rfidSheet.setColumnWidth(4, 100); // Hành Động
  rfidSheet.setColumnWidth(5, 130); // UID Thẻ
  rfidSheet.setColumnWidth(6, 110); // Trạng Thái
  
  // Add title
  const titleRange = rfidSheet.getRange(1, 1, 1, headers.length);
  titleRange.merge();
  titleRange.setValue('🔐 QUẢN LÝ RA VÀO VƯỜN 🔐');
  titleRange.setBackground('#BF360C');
  titleRange.setFontColor('white');
  titleRange.setFontWeight('bold');
  titleRange.setFontSize(16);
  titleRange.setHorizontalAlignment('center');
  titleRange.setVerticalAlignment('middle');
  rfidSheet.setRowHeight(1, 40);
  
  // Add headers row
  rfidSheet.getRange(2, 1, 1, headers.length).setValues([headers]);
  
  // Add analytics headers
  const analyticsHeaders = [
    '📈 PHÂN TÍCH RA VÀO 📈',
    '🔢 Tổng lượt truy cập',
    '⬅️ Lượt vào',
    '➡️ Lượt ra',
    '❌ Từ chối',
    '👑 Admin',
    '📊 Thống kê ngày'
  ];
  
  rfidSheet.getRange(2, 8, 1, analyticsHeaders.length).setValues([analyticsHeaders]);
  
  // Format analytics headers
  const analyticsHeaderRange = rfidSheet.getRange(2, 8, 1, analyticsHeaders.length);
  analyticsHeaderRange.setBackground('#D84315');
  analyticsHeaderRange.setFontColor('white');
  analyticsHeaderRange.setFontWeight('bold');
  analyticsHeaderRange.setFontSize(11);
  analyticsHeaderRange.setBorder(true, true, true, true, true, true, '#BF360C', 'SOLID_MEDIUM');
  analyticsHeaderRange.setHorizontalAlignment('center');
  analyticsHeaderRange.setVerticalAlignment('middle');
  
  console.log('✅ RFID Events sheet created with beautiful interface');
  return rfidSheet;
}

// ============================================================================
// HÀM TÍNH TOÁN TRỰC TIẾP LÊN GOOGLE SHEETS
// ============================================================================

function calculateGardenDataDirectly(spreadsheet) {
  const gardenSheet = spreadsheet.getSheetByName('Garden Data');
  if (!gardenSheet) {
    console.log('Garden Data sheet không tồn tại');
    return;
  }
  
  const lastRow = gardenSheet.getLastRow();
  if (lastRow < 2) {
    console.log('Không có dữ liệu để tính toán');
    return;
  }
  
  // Lấy dữ liệu từ cột A-I (dữ liệu gốc) - 9 cột vì có thêm cột giờ tưới
  const dataRange = gardenSheet.getRange(2, 1, lastRow - 1, 9);
  const data = dataRange.getValues();
  
  // Tính toán các chỉ số
  const calculations = calculateGardenMetrics(data);
  
  // Ghi trực tiếp vào cột J-Q (phân tích) - 9 cột sang phải
  writeGardenAnalyticsDirectly(gardenSheet, calculations);
  
  console.log('✅ Garden Data tính toán hoàn thành');
}

function calculateGardenMetrics(data) {
  let totalMoisture = 0;
  let totalWatering = 0;
  let totalDoorOpens = 0;
  let totalTemperature = 0;
  let totalHumidity = 0;
  let totalHealth = 0;
  let validDataCount = 0;
  
  data.forEach(row => {
    const moisture = parseFloat(row[1]) || 0;
    const watering = parseInt(row[2]) || 0;
    const doorOpens = parseInt(row[4]) || 0; // Cột 4 vì có thêm cột giờ tưới
    const temperature = parseFloat(row[5]) || 0;
    const humidity = parseFloat(row[6]) || 0;
    const health = parseInt(row[7]) || 0;
    
    if (moisture > 0 || watering > 0 || doorOpens > 0 || temperature > 0) {
      totalMoisture += moisture;
      totalWatering += watering;
      totalDoorOpens += doorOpens;
      totalTemperature += temperature;
      totalHumidity += humidity;
      totalHealth += health;
      validDataCount++;
    }
  });
  
  const avgMoisture = validDataCount > 0 ? parseFloat((totalMoisture / validDataCount).toFixed(2)) : 0;
  const avgTemperature = validDataCount > 0 ? parseFloat((totalTemperature / validDataCount).toFixed(2)) : 0;
  const avgHumidity = validDataCount > 0 ? parseFloat((totalHumidity / validDataCount).toFixed(2)) : 0;
  const avgHealth = validDataCount > 0 ? Math.round(totalHealth / validDataCount) : 0;
  
  // Tạo khuyến nghị dựa trên dữ liệu
  let recommendation = "Tưới nước bình thường";
  if (avgMoisture < 30) {
    recommendation = "Cần tưới nhiều hơn";
  } else if (avgMoisture > 80) {
    recommendation = "Giảm tưới nước";
  }
  
  return {
    avgMoisture: avgMoisture,
    totalWatering: totalWatering,
    totalDoorOpens: totalDoorOpens,
    avgTemperature: avgTemperature,
    avgHumidity: avgHumidity,
    avgHealth: avgHealth,
    recommendation: recommendation,
    dataCount: validDataCount
  };
}

function writeGardenAnalyticsDirectly(sheet, calculations) {
  // Xóa dữ liệu cũ trong cột J-Q (từ hàng 3 trở đi)
  const lastRow = sheet.getLastRow();
  if (lastRow > 2) {
    const analyticsRange = sheet.getRange(3, 10, lastRow - 2, 8);
    analyticsRange.clear();
  }
  
  // Ghi dữ liệu tính toán vào đúng cột (J, K, L, M, N, O, P, Q)
  sheet.getRange(3, 10).setValue(calculations.avgMoisture + '%'); // Cột J - Trung bình độ ẩm
  sheet.getRange(3, 11).setValue(calculations.totalWatering + ' lần'); // Cột K - Tổng lần tưới
  sheet.getRange(3, 12).setValue(calculations.avgWateringTime || 'N/A'); // Cột L - Giờ tưới TB
  sheet.getRange(3, 13).setValue(calculations.totalDoorOpens + ' lần'); // Cột M - Tổng lần mở cửa
  sheet.getRange(3, 14).setValue(calculations.avgTemperature + '°C'); // Cột N - Nhiệt độ TB
  sheet.getRange(3, 15).setValue(calculations.avgHumidity + '%'); // Cột O - Độ ẩm TB
  sheet.getRange(3, 16).setValue(calculations.avgHealth + '/100'); // Cột P - Sức khỏe TB
  sheet.getRange(3, 17).setValue(calculations.recommendation); // Cột Q - Khuyến nghị
  
  // Format dữ liệu với màu sắc cho từng cột
  sheet.getRange(3, 10).setBackground('#E8F5E8'); // Light green for moisture
  sheet.getRange(3, 10).setFontWeight('bold');
  sheet.getRange(3, 10).setFontSize(10);
  sheet.getRange(3, 10).setHorizontalAlignment('center');
  
  sheet.getRange(3, 11).setBackground('#E3F2FD'); // Light blue for watering
  sheet.getRange(3, 11).setFontWeight('bold');
  sheet.getRange(3, 11).setFontSize(10);
  sheet.getRange(3, 11).setHorizontalAlignment('center');
  
  sheet.getRange(3, 12).setBackground('#FFF8E1'); // Light yellow for watering time
  sheet.getRange(3, 12).setFontWeight('bold');
  sheet.getRange(3, 12).setFontSize(10);
  sheet.getRange(3, 12).setHorizontalAlignment('center');
  
  sheet.getRange(3, 13).setBackground('#FCE4EC'); // Light pink for door
  sheet.getRange(3, 13).setFontWeight('bold');
  sheet.getRange(3, 13).setFontSize(10);
  sheet.getRange(3, 13).setHorizontalAlignment('center');
  
  sheet.getRange(3, 14).setBackground('#F3E5F5'); // Light purple for temperature
  sheet.getRange(3, 14).setFontWeight('bold');
  sheet.getRange(3, 14).setFontSize(10);
  sheet.getRange(3, 14).setHorizontalAlignment('center');
  
  sheet.getRange(3, 15).setBackground('#E0F2F1'); // Light teal for humidity
  sheet.getRange(3, 15).setFontWeight('bold');
  sheet.getRange(3, 15).setFontSize(10);
  sheet.getRange(3, 15).setHorizontalAlignment('center');
  
  sheet.getRange(3, 16).setBackground('#FFF3E0'); // Light orange for health
  sheet.getRange(3, 16).setFontWeight('bold');
  sheet.getRange(3, 16).setFontSize(10);
  sheet.getRange(3, 16).setHorizontalAlignment('center');
  
  sheet.getRange(3, 17).setBackground('#FFEBEE'); // Light red for recommendation
  sheet.getRange(3, 17).setFontWeight('bold');
  sheet.getRange(3, 17).setFontSize(10);
  sheet.getRange(3, 17).setHorizontalAlignment('center');
  
  console.log('📊 Garden Analytics written with beautiful colors:', calculations);
}

function calculateRFIDEventsDirectly(spreadsheet) {
  const rfidSheet = spreadsheet.getSheetByName('RFID Events');
  if (!rfidSheet) {
    console.log('RFID Events sheet không tồn tại');
    return;
  }
  
  const lastRow = rfidSheet.getLastRow();
  if (lastRow < 2) {
    console.log('Không có dữ liệu RFID để tính toán');
    return;
  }
  
  // Lấy dữ liệu từ cột A-G (dữ liệu gốc) - 7 cột vì có thêm cột ngày ra vào
  const dataRange = rfidSheet.getRange(2, 1, lastRow - 1, 7);
  const data = dataRange.getValues();
  
  // Tính toán các chỉ số
  const calculations = calculateRFIDMetrics(data);
  
  // Ghi trực tiếp vào cột H-M (phân tích) - 7 cột sang phải
  writeRFIDAnalyticsDirectly(rfidSheet, calculations);
  
  console.log('✅ RFID Events tính toán hoàn thành');
}

function calculateRFIDMetrics(data) {
  let totalAccess = 0;
  let enterCount = 0;
  let exitCount = 0;
  let deniedCount = 0;
  let adminCount = 0;
  
  data.forEach(row => {
    const action = String(row[3] || '').toUpperCase();
    const role = String(row[2] || '').toUpperCase();
    
    totalAccess++;
    
    if (action.includes('ENTER') || action.includes('VÀO')) {
      enterCount++;
    } else if (action.includes('EXIT') || action.includes('RA')) {
      exitCount++;
    } else if (action.includes('DENIED') || action.includes('TỪ CHỐI')) {
      deniedCount++;
    }
    
    if (role.includes('ADMIN') || role.includes('QUẢN TRỊ')) {
      adminCount++;
    }
  });
  
  return {
    totalAccess: totalAccess,
    enterCount: enterCount,
    exitCount: exitCount,
    deniedCount: deniedCount,
    adminCount: adminCount
  };
}

function writeRFIDAnalyticsDirectly(sheet, calculations) {
  // Xóa dữ liệu cũ trong cột H-M (từ hàng 3 trở đi)
  const lastRow = sheet.getLastRow();
  if (lastRow > 2) {
    const analyticsRange = sheet.getRange(3, 8, lastRow - 2, 6);
    analyticsRange.clear();
  }
  
  // Ghi dữ liệu tính toán vào đúng cột (H, I, J, K, L, M)
  sheet.getRange(3, 8).setValue(calculations.totalAccess + ' lượt'); // Cột H - Tổng lượt truy cập
  sheet.getRange(3, 9).setValue(calculations.enterCount + ' lượt'); // Cột I - Lượt vào
  sheet.getRange(3, 10).setValue(calculations.exitCount + ' lượt'); // Cột J - Lượt ra
  sheet.getRange(3, 11).setValue(calculations.deniedCount + ' lượt'); // Cột K - Từ chối
  sheet.getRange(3, 12).setValue(calculations.adminCount + ' lượt'); // Cột L - Admin
  
  // Format dữ liệu với màu sắc cho từng cột
  sheet.getRange(3, 8).setBackground('#E8F5E8'); // Light green for total
  sheet.getRange(3, 8).setFontWeight('bold');
  sheet.getRange(3, 8).setFontSize(10);
  sheet.getRange(3, 8).setHorizontalAlignment('center');
  
  sheet.getRange(3, 9).setBackground('#E3F2FD'); // Light blue for enter
  sheet.getRange(3, 9).setFontWeight('bold');
  sheet.getRange(3, 9).setFontSize(10);
  sheet.getRange(3, 9).setHorizontalAlignment('center');
  
  sheet.getRange(3, 10).setBackground('#FFF8E1'); // Light yellow for exit
  sheet.getRange(3, 10).setFontWeight('bold');
  sheet.getRange(3, 10).setFontSize(10);
  sheet.getRange(3, 10).setHorizontalAlignment('center');
  
  sheet.getRange(3, 11).setBackground('#FCE4EC'); // Light pink for denied
  sheet.getRange(3, 11).setFontWeight('bold');
  sheet.getRange(3, 11).setFontSize(10);
  sheet.getRange(3, 11).setHorizontalAlignment('center');
  
  sheet.getRange(3, 12).setBackground('#F3E5F5'); // Light purple for admin
  sheet.getRange(3, 12).setFontWeight('bold');
  sheet.getRange(3, 12).setFontSize(10);
  sheet.getRange(3, 12).setHorizontalAlignment('center');
  
  console.log('📊 RFID Analytics written with beautiful colors:', calculations);
}

// Hàm thêm màu sắc cho các trạng thái RFID
function addRFIDStatusFormatting(sheet) {
  const lastRow = sheet.getLastRow();
  if (lastRow < 3) return; // Không có dữ liệu
  
  // Lấy dữ liệu từ cột Hành Động (cột 4) và Vai Trò (cột 3)
  const actionRange = sheet.getRange(3, 4, lastRow - 2, 1);
  const roleRange = sheet.getRange(3, 3, lastRow - 2, 1);
  
  // Format cho Hành Động
  const actions = actionRange.getValues();
  actions.forEach((row, index) => {
    const action = String(row[0] || '').toUpperCase();
    const cell = sheet.getRange(3 + index, 4);
    
    if (action.includes('ENTER') || action.includes('VÀO')) {
      cell.setBackground('#E8F5E8'); // Light green
      cell.setFontColor('#2E7D32');
      cell.setFontWeight('bold');
    } else if (action.includes('EXIT') || action.includes('RA')) {
      cell.setBackground('#FFEBEE'); // Light red
      cell.setFontColor('#C62828');
      cell.setFontWeight('bold');
    } else if (action.includes('DENIED') || action.includes('TỪ CHỐI')) {
      cell.setBackground('#FFF3E0'); // Light orange
      cell.setFontColor('#E65100');
      cell.setFontWeight('bold');
    }
  });
  
  // Format cho Vai Trò
  const roles = roleRange.getValues();
  roles.forEach((row, index) => {
    const role = String(row[0] || '').toUpperCase();
    const cell = sheet.getRange(3 + index, 3);
    
    if (role.includes('ADMIN') || role.includes('QUẢN TRỊ')) {
      cell.setBackground('#F3E5F5'); // Light purple
      cell.setFontColor('#7B1FA2');
      cell.setFontWeight('bold');
    } else if (role.includes('USER') || role.includes('NGƯỜI DÙNG')) {
      cell.setBackground('#E3F2FD'); // Light blue
      cell.setFontColor('#1976D2');
      cell.setFontWeight('bold');
    }
  });
  
  console.log('🎨 RFID Status formatting applied!');
}

// ============================================================================
// HÀM TÍNH TOÁN THEO YÊU CẦU CỤ THỂ
// ============================================================================

function calculateGardenOnly() {
  try {
    const spreadsheet = SpreadsheetApp.getActiveSpreadsheet();
    calculateGardenDataDirectly(spreadsheet);
    
    const result = {
      result: 'success',
      message: 'Tính toán Garden Data hoàn thành!',
      timestamp: new Date().toLocaleString('vi-VN')
    };
    
    return ContentService
      .createTextOutput(JSON.stringify(result))
      .setMimeType(ContentService.MimeType.JSON);
  } catch (error) {
    return ContentService
      .createTextOutput(JSON.stringify({
        result: 'error',
        message: 'Lỗi tính toán Garden Data: ' + error.toString()
      }))
      .setMimeType(ContentService.MimeType.JSON);
  }
}

function calculateRFIDOnly() {
  try {
    const spreadsheet = SpreadsheetApp.getActiveSpreadsheet();
    calculateRFIDEventsDirectly(spreadsheet);
    
    const result = {
      result: 'success',
      message: 'Tính toán RFID Events hoàn thành!',
      timestamp: new Date().toLocaleString('vi-VN')
    };
    
    return ContentService
      .createTextOutput(JSON.stringify(result))
      .setMimeType(ContentService.MimeType.JSON);
  } catch (error) {
    return ContentService
      .createTextOutput(JSON.stringify({
        result: 'error',
        message: 'Lỗi tính toán RFID Events: ' + error.toString()
      }))
      .setMimeType(ContentService.MimeType.JSON);
  }
}

function runAllCalculations() {
  try {
    console.log('🚀 Bắt đầu tính toán tất cả...');
    
    const spreadsheet = SpreadsheetApp.getActiveSpreadsheet();
    
    // Tính toán trực tiếp
    calculateGardenDataDirectly(spreadsheet);
    calculateRFIDEventsDirectly(spreadsheet);
    
    console.log('✅ Tất cả tính toán hoàn thành!');
    
    const result = {
      result: 'success',  
      message: 'Tất cả tính toán hoàn thành thành công!',
      timestamp: new Date().toLocaleString('vi-VN')
    };
    
    return ContentService
      .createTextOutput(JSON.stringify(result))
      .setMimeType(ContentService.MimeType.JSON);
    
  } catch (error) {
    console.error('❌ Lỗi trong quá trình tính toán:', error);
    return ContentService
      .createTextOutput(JSON.stringify({
        result: 'error',
        message: 'Lỗi trong quá trình tính toán: ' + error.toString()
      }))
      .setMimeType(ContentService.MimeType.JSON);
  }
}

function getOverviewData() {
  try {
    const spreadsheet = SpreadsheetApp.getActiveSpreadsheet();
    const overviewData = {
      result: 'success',
      message: 'Dữ liệu tổng quan',
      data: {
        gardenData: getGardenSummary(spreadsheet),
        rfidEvents: getRFIDSummary(spreadsheet),
        lastUpdate: new Date().toLocaleString('vi-VN')
      }
    };
    
    return ContentService
      .createTextOutput(JSON.stringify(overviewData))
      .setMimeType(ContentService.MimeType.JSON);
  } catch (error) {
    return ContentService
      .createTextOutput(JSON.stringify({
        result: 'error',
        message: 'Lỗi lấy dữ liệu tổng quan: ' + error.toString()
      }))
      .setMimeType(ContentService.MimeType.JSON);
  }
}

function getGardenSummary(spreadsheet) {
  const gardenSheet = spreadsheet.getSheetByName('Garden Data');
  if (!gardenSheet) return null;
  
  const lastRow = gardenSheet.getLastRow();
  if (lastRow < 2) return null;
  
  const dataRange = gardenSheet.getRange(2, 1, lastRow - 1, 8);
  const data = dataRange.getValues();
  
  return calculateGardenMetrics(data);
}

function getRFIDSummary(spreadsheet) {
  const rfidSheet = spreadsheet.getSheetByName('RFID Events');
  if (!rfidSheet) return null;
  
  const lastRow = rfidSheet.getLastRow();
  if (lastRow < 2) return null;
  
  const dataRange = rfidSheet.getRange(2, 1, lastRow - 1, 6);
  const data = dataRange.getValues();
  
  return calculateRFIDMetrics(data);
}

// ============================================================================
// HÀM TRIGGER TỰ ĐỘNG (TÙY CHỌN)
// ============================================================================

function createTimeTrigger() {
  // Xóa tất cả trigger cũ
  ScriptApp.getProjectTriggers().forEach(trigger => {
    ScriptApp.deleteTrigger(trigger);
  });
  
  // Tạo trigger mới chạy mỗi giờ
  ScriptApp.newTrigger('runAllCalculations')
    .timeBased()
    .everyHours(1)
    .create();
    
  console.log('✅ Đã tạo trigger tự động chạy mỗi giờ');
}

function onEdit(e) {
  // Tự động tính toán khi có thay đổi dữ liệu
  const sheet = e.source.getActiveSheet();
  const sheetName = sheet.getName();
  
  if (sheetName === 'Garden Data' || sheetName === 'RFID Events') {
    console.log(`🔄 Tự động tính toán cho sheet: ${sheetName}`);
    
    try {
      if (sheetName === 'Garden Data') {
        calculateGardenDataDirectly(e.source);
      } else if (sheetName === 'RFID Events') {
        calculateRFIDEventsDirectly(e.source);
      }
    } catch (error) {
      console.error('❌ Lỗi tự động tính toán:', error);
    }
  }
}
