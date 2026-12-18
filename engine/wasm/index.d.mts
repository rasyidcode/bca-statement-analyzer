/** Integer string in hundredths of a rupiah. */
export type Money = string;
export interface Transaction {
    date: string;
    type: 'credit' | 'debit';
    amount: Money;
    balance: Money;
    description: string;
    category: string;
}

export interface CashFlow {
    count: number;
    credits: Money;
    debits: Money;
    net: Money;
}

export interface Statement {
    account: {
        number: string | null;
        holder: string | null;
        type: string | null;
        branch: string | null;
    };
    period: string | null;
    currency: 'IDR';
    currency_assumed: boolean;
    scale: 2;
    opening: Money;
    closing: Money;
    credits: Money;
    debits: Money;
    count: number;
    transactions: Transaction[];
    analytics: {
        net: Money;
        average: Money;
        average_debit: Money;
        average_credit: Money;
        largest_debit_index: number | null;
        largest_credit_index: number | null;
        daily: (CashFlow & { date: string })[];
        categories: (CashFlow & { category: string })[];
    };
}

export type Analyze = (text: string, year?: number) => Statement;
export function createAnalyzer(): Promise<Analyze>;
