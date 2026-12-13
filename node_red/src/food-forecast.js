const DAY_MS = 24 * 60 * 60 * 1000;
const MIN_DAYS = 3;
const REFILL_INCREASE = 10;

const dayFormat = new Intl.DateTimeFormat("vi-VN", {
    timeZone: "Asia/Ho_Chi_Minh",
    day: "2-digit",
    month: "2-digit",
    year: "numeric"
});
const numberFormat = new Intl.NumberFormat("vi-VN", { maximumFractionDigits: 1 });

function latestReadingPerDay(rows) {
    const readingsByDay = new Map();

    for (const row of rows) {
        const time = typeof row?.created_at === "string" ? Date.parse(row.created_at) : NaN;
        const rawPercent = row?.food_percentage;
        const percent = typeof rawPercent === "string" && rawPercent.trim()
            ? Number(rawPercent)
            : rawPercent;

        if (!Number.isFinite(time) || !Number.isFinite(percent) || percent < 0 || percent > 100) {
            continue;
        }

        const day = dayFormat.format(time);
        const previous = readingsByDay.get(day);
        if (!previous || time >= previous.time) {
            readingsByDay.set(day, { time, percent });
        }
    }

    return [...readingsByDay.values()].sort((a, b) => a.time - b.time);
}

function fitLinearRegression(readings, latestTime) {
    // Hồi quy y = a + bx. x tính bằng ngày, với bản đo cuối tại x = 0.
    const points = readings.map(({ time, percent }) => ({
        x: (time - latestTime) / DAY_MS,
        y: percent
    }));
    const meanX = points.reduce((sum, point) => sum + point.x, 0) / points.length;
    const meanY = points.reduce((sum, point) => sum + point.y, 0) / points.length;

    let covariance = 0;
    let variance = 0;
    for (const { x, y } of points) {
        covariance += (x - meanX) * (y - meanY);
        variance += (x - meanX) ** 2;
    }

    const slope = covariance / variance;
    return { slope, intercept: meanY - slope * meanX };
}

function forecastFood(rows, now = Date.now()) {
    if (!Array.isArray(rows)) {
        return "Không đọc được lịch sử thức ăn để dự báo.";
    }

    const readings = latestReadingPerDay(rows);
    const latest = readings.at(-1);
    if (latest?.percent === 0) {
        return "Bản đo gần nhất (" + dayFormat.format(latest.time) + ") ghi nhận 0% hạt.";
    }

    // Mức tăng từ 10 điểm phần trăm được xem là một lần châm hạt.
    const refillIndex = readings.findLastIndex((reading, index) =>
        index > 0 && reading.percent - readings[index - 1].percent >= REFILL_INCREASE
    );
    const recent = readings.slice(Math.max(0, refillIndex));
    if (recent.length < MIN_DAYS) {
        const ending = refillIndex >= 0 ? " sau lần châm hạt gần nhất." : ".";
        return "Cần ít nhất 3 ngày có bản đo để dự báo" + ending;
    }

    const { slope, intercept } = fitLinearRegression(recent, latest.time);
    if (slope >= 0) {
        return "Lịch sử chưa có xu hướng giảm để ước tính ngày hết hạt.";
    }

    // Cho y = 0 để tính thời điểm hết hạt từ bản đo gần nhất.
    const daysFromLatest = -intercept / slope;
    const emptyDate = new Date(latest.time + daysFromLatest * DAY_MS);
    if (!Number.isFinite(emptyDate.getTime()) || daysFromLatest <= 0) {
        return "Cần thêm bản đo để ước tính ngày hết hạt.";
    }

    const date = dayFormat.format(emptyDate);
    const remainingDays = (emptyDate.getTime() - now) / DAY_MS;
    if (remainingDays <= 0) {
        return "Mốc dự báo " + date + " đã qua. Cần cập nhật bản đo.";
    }

    const daysText = remainingDays < 1
        ? "dưới 1 ngày"
        : "khoảng " + numberFormat.format(remainingDays) + " ngày";
    return "Dự kiến hết hạt ngày " + date + " · Còn " + daysText;
}

module.exports = forecastFood;
