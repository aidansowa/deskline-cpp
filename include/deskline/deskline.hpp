#pragma once
// Deskline C++ SDK for the Deskline unified API, header only.
// Not yet published to vcpkg or Conan Center. Evidence is local build,
// unit test, install, and clean consumer checks unless deskline.dev states more.
// Dependencies: libcurl, nlohmann/json, OpenSSL.
#include <curl/curl.h>
#include <nlohmann/json.hpp>
#include <openssl/hmac.h>
#include <chrono>
#include <random>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>
namespace deskline {
using json=nlohmann::json;
inline const char* version(){return "0.1.0";}
inline const std::vector<std::string>& recordTypes(){static std::vector<std::string> v={"customers","items","invoices","payments","vendors","bills","bill-payments","accounts","classes","terms","estimates","sales-orders","sales-receipts","credit-memos","purchase-orders","employees","customer-types","vendor-types","job-types","sales-reps","sales-tax-codes","payment-methods","ship-methods","currencies","price-levels","checks","deposits","journal-entries","transfers","vendor-credits","item-receipts","other-names","customer-messages","vehicles","date-driven-terms","credit-card-charges","credit-card-credits","charges","time-trackings","sales-tax-payment-checks","bill-payment-credit-cards","ar-refund-credit-cards","vehicle-mileages","inventory-adjustments","build-assemblies","inventory-transfers","liability-adjustments","ytd-adjustments","billing-rates","payroll-wage-items","payroll-non-wage-items","inventory-sites","inventory-site-locations","unit-of-measure-sets","workers-comp-codes","to-dos","company","host","preferences","special-accounts","item-sites","deleted-lists","deleted-transactions"};return v;}
inline const std::vector<std::string>& reportTypes(){static std::vector<std::string> v={"profit-and-loss","balance-sheet","trial-balance","general-ledger","ar-aging","ap-aging","sales-by-customer","sales-by-item","purchases-by-vendor","purchases-by-account","inventory-valuation","inventory-stock-status","job-profitability","budget-vs-actual","open-sales-orders","open-purchase-orders","profit-and-loss-by-class","profit-and-loss-by-month","profit-and-loss-by-quarter","profit-and-loss-by-year","cash-flow-summary","cash-flow-by-month","cash-flow-by-account","general-ledger-by-account","income-by-account","expenses-by-account","expenses-by-vendor","expenses-by-class","sales-summary","sales-by-class","sales-by-sales-rep","sales-by-customer-type","sales-by-payment-method","sales-by-terms","sales-by-month","sales-by-item-type","customer-sales-detail","open-invoices","overdue-invoices","ar-aging-detail","customer-balance-summary","customer-ledger","payments-received-by-customer","payments-received-by-method","unapplied-payments","open-credit-memos","purchases-summary","purchases-by-item","purchases-by-class","purchases-by-terms","purchases-by-month","purchases-by-vendor-type","open-bills","overdue-bills","ap-aging-detail","vendor-balance-summary","vendor-ledger","bill-payments-by-method","unapplied-bill-payments","open-vendor-credits","purchase-orders-by-item","item-receipts-by-vendor","inventory-by-item-type","inventory-by-account","inventory-negative-stock","inventory-missing-cost","inventory-sales-velocity","item-margin-summary","job-profitability-by-job-type","job-estimates-vs-actuals","job-cost-summary","budget-vs-actual-by-month","budget-vs-actual-by-account","budget-vs-actual-by-class","sales-tax-summary","sales-tax-by-code","sales-tax-by-customer","payroll-summary-derived","transaction-list","transaction-list-by-type","transaction-list-by-status","transaction-list-by-month","voided-transactions","deposits-by-account","journal-entries-by-account","transfers-by-account","estimates-by-customer","sales-orders-by-customer","account-listing","item-listing"};return v;}
struct Error:std::runtime_error {
 int status; std::string code,fix,guideUrl,requestId;
 Error(int s,std::string c,std::string m,std::string f,std::string g,std::string r)
  :std::runtime_error(m),status(s),code(c),fix(f),guideUrl(g),requestId(r){}
};
class Client {
 std::string base_,key_; public: int maxRetries=2;
 public:
 Client(std::string base,std::string key):key_(key){base_=base;while(!base_.empty()&&base_.back()=='/')base_.pop_back();}
 static std::string enc(const std::string& s){char* e=curl_easy_escape(nullptr,s.c_str(),(int)s.size());std::string out=e?e:"";curl_free(e);return out;}
 private:
 static size_t writeCb(char* p,size_t n,size_t m,void* u){((std::string*)u)->append(p,n*m);return n*m;}
 std::string uuid(){std::random_device rd;char buf[37];snprintf(buf,sizeof buf,"%08x-%04x-4%03x-%04x-%012llx",rd(),rd()&0xffff,rd()&0xfff,0x8000|(rd()&0x3fff),(unsigned long long)rd()<<32|rd());return buf;}
 std::string doRequest(const std::string& method,const std::string& path,json query=json::object(),json body=nullptr,std::string idem="",bool disable=false){
  std::string key=method=="GET"?"":(!idem.empty()?idem:(disable?"":uuid()));
  bool safe=method=="GET"||!key.empty();
  std::string qs; for(auto& [k,v]:query.items()) if(!v.is_null()) qs+=(qs.empty()?"?":"&")+enc(k)+"="+enc(v.is_string()?v.get<std::string>():v.dump());
  std::string payload=body.is_null()?"":body.dump();
  for(int attempt=0;;attempt++){
   CURL* c=curl_easy_init(); std::string raw; struct curl_slist* h=nullptr;
   h=curl_slist_append(h,("Authorization: Bearer "+key_).c_str());
   h=curl_slist_append(h,"Content-Type: application/json");
   h=curl_slist_append(h,("User-Agent: deskline-cpp/"+std::string(version())).c_str());
   if(!key.empty()) h=curl_slist_append(h,("Idempotency-Key: "+key).c_str());
   curl_easy_setopt(c,CURLOPT_URL,(base_+path+qs).c_str());
   curl_easy_setopt(c,CURLOPT_CUSTOMREQUEST,method.c_str());
   curl_easy_setopt(c,CURLOPT_HTTPHEADER,h);
   if(!body.is_null()){curl_easy_setopt(c,CURLOPT_POSTFIELDS,payload.c_str());curl_easy_setopt(c,CURLOPT_POSTFIELDSIZE,(long)payload.size());}
   curl_easy_setopt(c,CURLOPT_WRITEFUNCTION,writeCb); curl_easy_setopt(c,CURLOPT_WRITEDATA,&raw);
   CURLcode rc=curl_easy_perform(c); long status=0; curl_easy_getinfo(c,CURLINFO_RESPONSE_CODE,&status);
   curl_slist_free_all(h); curl_easy_cleanup(c);
   if(rc!=CURLE_OK){ if(safe&&attempt<maxRetries){std::this_thread::sleep_for(std::chrono::milliseconds(250<<attempt));continue;} throw Error(0,"TRANSPORT_ERROR",curl_easy_strerror(rc),"","",""); }
   if(safe&&attempt<maxRetries&&(status==429||status==502||status==503||status==504)){std::this_thread::sleep_for(std::chrono::milliseconds(250<<attempt));continue;}
   if(status>=400){ json d=json::parse(raw,nullptr,false); auto e=d.value("error",json::object());
    throw Error((int)status,e.value("code","UNKNOWN_ERROR"),e.value("message","Deskline request failed."),e.value("fix",""),e.value("guideUrl",""),e.value("details",json::object()).value("requestId","")); }
   return raw;
  }
 }
 public:
 json request(const std::string& m,const std::string& p,json q=json::object(),json b=nullptr){auto raw=doRequest(m,p,q,b);return raw.empty()?json::object():json::parse(raw);}
 std::string requestText(const std::string& m,const std::string& p,json q=json::object()){return doRequest(m,p,q);}
 json listRecords(const std::string& conn,const std::string& t,json opts=json::object()){return request("GET","/v1/connections/"+enc(conn)+"/"+t,opts);}
 json getRecord(const std::string& conn,const std::string& t,const std::string& id){return request("GET","/v1/connections/"+enc(conn)+"/"+t+"/"+enc(id));}
 json createRecord(const std::string& conn,const std::string& t,json input){return request("POST","/v1/connections/"+enc(conn)+"/"+t,json::object(),input);}
 json updateRecord(const std::string& conn,const std::string& t,const std::string& id,json input){return request("PATCH","/v1/connections/"+enc(conn)+"/"+t+"/"+enc(id),json::object(),input);}
 json voidRecord(const std::string& conn,const std::string& t,const std::string& id,const std::string& edit){return request("POST","/v1/connections/"+enc(conn)+"/"+t+"/"+enc(id)+"/void",json::object(),json{{"editSequence",edit},{"confirm",true}});}
 json deleteRecord(const std::string& conn,const std::string& t,const std::string& id,const std::string& edit){return request("DELETE","/v1/connections/"+enc(conn)+"/"+t+"/"+enc(id),json::object(),json{{"editSequence",edit},{"confirm",true}});}
 std::vector<json> listAllRecords(const std::string& conn,const std::string& t,json opts=json::object()){
  std::vector<json> out;
  while(true){auto page=listRecords(conn,t,opts);auto data=page.value("data",json::array());
   for(auto& r:data)out.push_back(r);
   if(!page.contains("nextCursor")||page["nextCursor"].is_null()||data.empty())break;
   opts["cursor"]=page["nextCursor"];}
  return out;
 }
 json setCustomFields(const std::string& conn,const std::string& t,const std::string& id,json fields){
  auto d=getRecord(conn,t,id).value("data",json::object());
  auto merged=d.value("customFields",json::object()); merged.update(fields);
  return updateRecord(conn,t,id,json{{"customFields",merged},{"editSequence",d.value("editSequence","")}});
 }
 json rawQbxml(const std::string& conn,json body){auto raw=doRequest("POST","/v1/connections/"+enc(conn)+"/raw-qbxml",json::object(),body,"",true);return json::parse(raw);}
 json batch(const std::string& conn,json operations,bool preview=false){return request("POST","/v1/connections/"+enc(conn)+"/batch",json::object(),json{{"operations",operations},{"preview",preview}});}
 json listCustomers(const std::string& conn,json opts=json::object()){return listRecords(conn,"customers",opts);}
 json getCustomer(const std::string& conn,const std::string& id){return getRecord(conn,"customers",id);}
 json createCustomer(const std::string& conn,json input){return createRecord(conn,"customers",input);}
 json updateCustomer(const std::string& conn,const std::string& id,json input){return updateRecord(conn,"customers",id,input);}
 json listItems(const std::string& conn,json opts=json::object()){return listRecords(conn,"items",opts);}
 json getItem(const std::string& conn,const std::string& id){return getRecord(conn,"items",id);}
 json createItem(const std::string& conn,json input){return createRecord(conn,"items",input);}
 json updateItem(const std::string& conn,const std::string& id,json input){return updateRecord(conn,"items",id,input);}
 json listInvoices(const std::string& conn,json opts=json::object()){return listRecords(conn,"invoices",opts);}
 json getInvoice(const std::string& conn,const std::string& id){return getRecord(conn,"invoices",id);}
 json createInvoice(const std::string& conn,json input){return createRecord(conn,"invoices",input);}
 json updateInvoice(const std::string& conn,const std::string& id,json input){return updateRecord(conn,"invoices",id,input);}
 json voidInvoice(const std::string& conn,const std::string& id,const std::string& edit){return voidRecord(conn,"invoices",id,edit);}
 json listPayments(const std::string& conn,json opts=json::object()){return listRecords(conn,"payments",opts);}
 json getPayment(const std::string& conn,const std::string& id){return getRecord(conn,"payments",id);}
 json createPayment(const std::string& conn,json input){return createRecord(conn,"payments",input);}
 json updatePayment(const std::string& conn,const std::string& id,json input){return updateRecord(conn,"payments",id,input);}
 json voidPayment(const std::string& conn,const std::string& id,const std::string& edit){return voidRecord(conn,"payments",id,edit);}
 json listVendors(const std::string& conn,json opts=json::object()){return listRecords(conn,"vendors",opts);}
 json getVendor(const std::string& conn,const std::string& id){return getRecord(conn,"vendors",id);}
 json createVendor(const std::string& conn,json input){return createRecord(conn,"vendors",input);}
 json updateVendor(const std::string& conn,const std::string& id,json input){return updateRecord(conn,"vendors",id,input);}
 json listBills(const std::string& conn,json opts=json::object()){return listRecords(conn,"bills",opts);}
 json getBill(const std::string& conn,const std::string& id){return getRecord(conn,"bills",id);}
 json createBill(const std::string& conn,json input){return createRecord(conn,"bills",input);}
 json updateBill(const std::string& conn,const std::string& id,json input){return updateRecord(conn,"bills",id,input);}
 json voidBill(const std::string& conn,const std::string& id,const std::string& edit){return voidRecord(conn,"bills",id,edit);}
 json listBillPayments(const std::string& conn,json opts=json::object()){return listRecords(conn,"bill-payments",opts);}
 json getBillPayment(const std::string& conn,const std::string& id){return getRecord(conn,"bill-payments",id);}
 json createBillPayment(const std::string& conn,json input){return createRecord(conn,"bill-payments",input);}
 json updateBillPayment(const std::string& conn,const std::string& id,json input){return updateRecord(conn,"bill-payments",id,input);}
 json voidBillPayment(const std::string& conn,const std::string& id,const std::string& edit){return voidRecord(conn,"bill-payments",id,edit);}
 json listAccounts(const std::string& conn,json opts=json::object()){return listRecords(conn,"accounts",opts);}
 json getAccount(const std::string& conn,const std::string& id){return getRecord(conn,"accounts",id);}
 json createAccount(const std::string& conn,json input){return createRecord(conn,"accounts",input);}
 json updateAccount(const std::string& conn,const std::string& id,json input){return updateRecord(conn,"accounts",id,input);}
 json listClasses(const std::string& conn,json opts=json::object()){return listRecords(conn,"classes",opts);}
 json getClass(const std::string& conn,const std::string& id){return getRecord(conn,"classes",id);}
 json createClass(const std::string& conn,json input){return createRecord(conn,"classes",input);}
 json updateClass(const std::string& conn,const std::string& id,json input){return updateRecord(conn,"classes",id,input);}
 json listTerms(const std::string& conn,json opts=json::object()){return listRecords(conn,"terms",opts);}
 json getTerms(const std::string& conn,const std::string& id){return getRecord(conn,"terms",id);}
 json createTerms(const std::string& conn,json input){return createRecord(conn,"terms",input);}
 json updateTerms(const std::string& conn,const std::string& id,json input){return updateRecord(conn,"terms",id,input);}
 json listEstimates(const std::string& conn,json opts=json::object()){return listRecords(conn,"estimates",opts);}
 json getEstimate(const std::string& conn,const std::string& id){return getRecord(conn,"estimates",id);}
 json createEstimate(const std::string& conn,json input){return createRecord(conn,"estimates",input);}
 json updateEstimate(const std::string& conn,const std::string& id,json input){return updateRecord(conn,"estimates",id,input);}
 json listSalesOrders(const std::string& conn,json opts=json::object()){return listRecords(conn,"sales-orders",opts);}
 json getSalesOrder(const std::string& conn,const std::string& id){return getRecord(conn,"sales-orders",id);}
 json createSalesOrder(const std::string& conn,json input){return createRecord(conn,"sales-orders",input);}
 json updateSalesOrder(const std::string& conn,const std::string& id,json input){return updateRecord(conn,"sales-orders",id,input);}
 json listSalesReceipts(const std::string& conn,json opts=json::object()){return listRecords(conn,"sales-receipts",opts);}
 json getSalesReceipt(const std::string& conn,const std::string& id){return getRecord(conn,"sales-receipts",id);}
 json createSalesReceipt(const std::string& conn,json input){return createRecord(conn,"sales-receipts",input);}
 json updateSalesReceipt(const std::string& conn,const std::string& id,json input){return updateRecord(conn,"sales-receipts",id,input);}
 json voidSalesReceipt(const std::string& conn,const std::string& id,const std::string& edit){return voidRecord(conn,"sales-receipts",id,edit);}
 json listCreditMemos(const std::string& conn,json opts=json::object()){return listRecords(conn,"credit-memos",opts);}
 json getCreditMemo(const std::string& conn,const std::string& id){return getRecord(conn,"credit-memos",id);}
 json createCreditMemo(const std::string& conn,json input){return createRecord(conn,"credit-memos",input);}
 json updateCreditMemo(const std::string& conn,const std::string& id,json input){return updateRecord(conn,"credit-memos",id,input);}
 json voidCreditMemo(const std::string& conn,const std::string& id,const std::string& edit){return voidRecord(conn,"credit-memos",id,edit);}
 json listPurchaseOrders(const std::string& conn,json opts=json::object()){return listRecords(conn,"purchase-orders",opts);}
 json getPurchaseOrder(const std::string& conn,const std::string& id){return getRecord(conn,"purchase-orders",id);}
 json createPurchaseOrder(const std::string& conn,json input){return createRecord(conn,"purchase-orders",input);}
 json updatePurchaseOrder(const std::string& conn,const std::string& id,json input){return updateRecord(conn,"purchase-orders",id,input);}
 json listEmployees(const std::string& conn,json opts=json::object()){return listRecords(conn,"employees",opts);}
 json getEmployee(const std::string& conn,const std::string& id){return getRecord(conn,"employees",id);}
 json createEmployee(const std::string& conn,json input){return createRecord(conn,"employees",input);}
 json updateEmployee(const std::string& conn,const std::string& id,json input){return updateRecord(conn,"employees",id,input);}
 json listCustomerTypes(const std::string& conn,json opts=json::object()){return listRecords(conn,"customer-types",opts);}
 json getCustomerType(const std::string& conn,const std::string& id){return getRecord(conn,"customer-types",id);}
 json createCustomerType(const std::string& conn,json input){return createRecord(conn,"customer-types",input);}
 json updateCustomerType(const std::string& conn,const std::string& id,json input){return updateRecord(conn,"customer-types",id,input);}
 json listVendorTypes(const std::string& conn,json opts=json::object()){return listRecords(conn,"vendor-types",opts);}
 json getVendorType(const std::string& conn,const std::string& id){return getRecord(conn,"vendor-types",id);}
 json createVendorType(const std::string& conn,json input){return createRecord(conn,"vendor-types",input);}
 json updateVendorType(const std::string& conn,const std::string& id,json input){return updateRecord(conn,"vendor-types",id,input);}
 json listJobTypes(const std::string& conn,json opts=json::object()){return listRecords(conn,"job-types",opts);}
 json getJobType(const std::string& conn,const std::string& id){return getRecord(conn,"job-types",id);}
 json createJobType(const std::string& conn,json input){return createRecord(conn,"job-types",input);}
 json updateJobType(const std::string& conn,const std::string& id,json input){return updateRecord(conn,"job-types",id,input);}
 json listSalesReps(const std::string& conn,json opts=json::object()){return listRecords(conn,"sales-reps",opts);}
 json getSalesRep(const std::string& conn,const std::string& id){return getRecord(conn,"sales-reps",id);}
 json createSalesRep(const std::string& conn,json input){return createRecord(conn,"sales-reps",input);}
 json updateSalesRep(const std::string& conn,const std::string& id,json input){return updateRecord(conn,"sales-reps",id,input);}
 json listSalesTaxCodes(const std::string& conn,json opts=json::object()){return listRecords(conn,"sales-tax-codes",opts);}
 json getSalesTaxCode(const std::string& conn,const std::string& id){return getRecord(conn,"sales-tax-codes",id);}
 json createSalesTaxCode(const std::string& conn,json input){return createRecord(conn,"sales-tax-codes",input);}
 json updateSalesTaxCode(const std::string& conn,const std::string& id,json input){return updateRecord(conn,"sales-tax-codes",id,input);}
 json listPaymentMethods(const std::string& conn,json opts=json::object()){return listRecords(conn,"payment-methods",opts);}
 json getPaymentMethod(const std::string& conn,const std::string& id){return getRecord(conn,"payment-methods",id);}
 json createPaymentMethod(const std::string& conn,json input){return createRecord(conn,"payment-methods",input);}
 json updatePaymentMethod(const std::string& conn,const std::string& id,json input){return updateRecord(conn,"payment-methods",id,input);}
 json listShipMethods(const std::string& conn,json opts=json::object()){return listRecords(conn,"ship-methods",opts);}
 json getShipMethod(const std::string& conn,const std::string& id){return getRecord(conn,"ship-methods",id);}
 json createShipMethod(const std::string& conn,json input){return createRecord(conn,"ship-methods",input);}
 json updateShipMethod(const std::string& conn,const std::string& id,json input){return updateRecord(conn,"ship-methods",id,input);}
 json listCurrencies(const std::string& conn,json opts=json::object()){return listRecords(conn,"currencies",opts);}
 json getCurrency(const std::string& conn,const std::string& id){return getRecord(conn,"currencies",id);}
 json createCurrency(const std::string& conn,json input){return createRecord(conn,"currencies",input);}
 json updateCurrency(const std::string& conn,const std::string& id,json input){return updateRecord(conn,"currencies",id,input);}
 json listPriceLevels(const std::string& conn,json opts=json::object()){return listRecords(conn,"price-levels",opts);}
 json getPriceLevel(const std::string& conn,const std::string& id){return getRecord(conn,"price-levels",id);}
 json createPriceLevel(const std::string& conn,json input){return createRecord(conn,"price-levels",input);}
 json updatePriceLevel(const std::string& conn,const std::string& id,json input){return updateRecord(conn,"price-levels",id,input);}
 json listChecks(const std::string& conn,json opts=json::object()){return listRecords(conn,"checks",opts);}
 json getCheck(const std::string& conn,const std::string& id){return getRecord(conn,"checks",id);}
 json createCheck(const std::string& conn,json input){return createRecord(conn,"checks",input);}
 json updateCheck(const std::string& conn,const std::string& id,json input){return updateRecord(conn,"checks",id,input);}
 json voidCheck(const std::string& conn,const std::string& id,const std::string& edit){return voidRecord(conn,"checks",id,edit);}
 json listDeposits(const std::string& conn,json opts=json::object()){return listRecords(conn,"deposits",opts);}
 json getDeposit(const std::string& conn,const std::string& id){return getRecord(conn,"deposits",id);}
 json createDeposit(const std::string& conn,json input){return createRecord(conn,"deposits",input);}
 json updateDeposit(const std::string& conn,const std::string& id,json input){return updateRecord(conn,"deposits",id,input);}
 json voidDeposit(const std::string& conn,const std::string& id,const std::string& edit){return voidRecord(conn,"deposits",id,edit);}
 json listJournalEntries(const std::string& conn,json opts=json::object()){return listRecords(conn,"journal-entries",opts);}
 json getJournalEntry(const std::string& conn,const std::string& id){return getRecord(conn,"journal-entries",id);}
 json createJournalEntry(const std::string& conn,json input){return createRecord(conn,"journal-entries",input);}
 json updateJournalEntry(const std::string& conn,const std::string& id,json input){return updateRecord(conn,"journal-entries",id,input);}
 json voidJournalEntry(const std::string& conn,const std::string& id,const std::string& edit){return voidRecord(conn,"journal-entries",id,edit);}
 json listTransfers(const std::string& conn,json opts=json::object()){return listRecords(conn,"transfers",opts);}
 json getTransfer(const std::string& conn,const std::string& id){return getRecord(conn,"transfers",id);}
 json createTransfer(const std::string& conn,json input){return createRecord(conn,"transfers",input);}
 json updateTransfer(const std::string& conn,const std::string& id,json input){return updateRecord(conn,"transfers",id,input);}
 json voidTransfer(const std::string& conn,const std::string& id,const std::string& edit){return voidRecord(conn,"transfers",id,edit);}
 json listVendorCredits(const std::string& conn,json opts=json::object()){return listRecords(conn,"vendor-credits",opts);}
 json getVendorCredit(const std::string& conn,const std::string& id){return getRecord(conn,"vendor-credits",id);}
 json createVendorCredit(const std::string& conn,json input){return createRecord(conn,"vendor-credits",input);}
 json updateVendorCredit(const std::string& conn,const std::string& id,json input){return updateRecord(conn,"vendor-credits",id,input);}
 json voidVendorCredit(const std::string& conn,const std::string& id,const std::string& edit){return voidRecord(conn,"vendor-credits",id,edit);}
 json listItemReceipts(const std::string& conn,json opts=json::object()){return listRecords(conn,"item-receipts",opts);}
 json getItemReceipt(const std::string& conn,const std::string& id){return getRecord(conn,"item-receipts",id);}
 json createItemReceipt(const std::string& conn,json input){return createRecord(conn,"item-receipts",input);}
 json updateItemReceipt(const std::string& conn,const std::string& id,json input){return updateRecord(conn,"item-receipts",id,input);}
 json voidItemReceipt(const std::string& conn,const std::string& id,const std::string& edit){return voidRecord(conn,"item-receipts",id,edit);}
 json listOtherNames(const std::string& conn,json opts=json::object()){return listRecords(conn,"other-names",opts);}
 json getOtherName(const std::string& conn,const std::string& id){return getRecord(conn,"other-names",id);}
 json createOtherName(const std::string& conn,json input){return createRecord(conn,"other-names",input);}
 json updateOtherName(const std::string& conn,const std::string& id,json input){return updateRecord(conn,"other-names",id,input);}
 json listCustomerMessages(const std::string& conn,json opts=json::object()){return listRecords(conn,"customer-messages",opts);}
 json getCustomerMessage(const std::string& conn,const std::string& id){return getRecord(conn,"customer-messages",id);}
 json createCustomerMessage(const std::string& conn,json input){return createRecord(conn,"customer-messages",input);}
 json updateCustomerMessage(const std::string& conn,const std::string& id,json input){return updateRecord(conn,"customer-messages",id,input);}
 json listVehicles(const std::string& conn,json opts=json::object()){return listRecords(conn,"vehicles",opts);}
 json getVehicle(const std::string& conn,const std::string& id){return getRecord(conn,"vehicles",id);}
 json createVehicle(const std::string& conn,json input){return createRecord(conn,"vehicles",input);}
 json updateVehicle(const std::string& conn,const std::string& id,json input){return updateRecord(conn,"vehicles",id,input);}
 json listDateDrivenTerms(const std::string& conn,json opts=json::object()){return listRecords(conn,"date-driven-terms",opts);}
 json getDateDrivenTerms(const std::string& conn,const std::string& id){return getRecord(conn,"date-driven-terms",id);}
 json createDateDrivenTerms(const std::string& conn,json input){return createRecord(conn,"date-driven-terms",input);}
 json updateDateDrivenTerms(const std::string& conn,const std::string& id,json input){return updateRecord(conn,"date-driven-terms",id,input);}
 json getConnectionStatus(const std::string& connectionId){return request("GET","/v1/connections/"+enc(connectionId)+"/status");}
 json getSyncSchedule(const std::string& connectionId){return request("GET","/v1/connections/"+enc(connectionId)+"/sync-schedule");}
 json setSyncSchedule(const std::string& connectionId,json params=json::object()){return request("PATCH","/v1/connections/"+enc(connectionId)+"/sync-schedule",json::object(),params);}
 json previewWrite(const std::string& connectionId,json params=json::object()){return request("POST","/v1/connections/"+enc(connectionId)+"/preview",json::object(),params);}
 json getClosingDate(const std::string& connectionId){return request("GET","/v1/connections/"+enc(connectionId)+"/closing-date");}
 json setClosingDate(const std::string& connectionId,json params=json::object()){return request("PATCH","/v1/connections/"+enc(connectionId)+"/closing-date",json::object(),params);}
 json getSchema(const std::string& connectionId){return request("GET","/v1/connections/"+enc(connectionId)+"/schema");}
 json listCustomFieldDefinitions(const std::string& connectionId,json params=json::object()){return request("GET","/v1/connections/"+enc(connectionId)+"/custom-field-definitions",params);}
 json getCustomFieldDefinition(const std::string& connectionId, const std::string& definitionId){return request("GET","/v1/connections/"+enc(connectionId)+"/custom-field-definitions/"+enc(definitionId)+"");}
 json createCustomFieldDefinition(const std::string& connectionId,json params=json::object()){return request("POST","/v1/connections/"+enc(connectionId)+"/custom-field-definitions",json::object(),params);}
 json updateCustomFieldDefinition(const std::string& connectionId, const std::string& definitionId,json params=json::object()){return request("PATCH","/v1/connections/"+enc(connectionId)+"/custom-field-definitions/"+enc(definitionId)+"",json::object(),params);}
 json deleteCustomFieldDefinition(const std::string& connectionId, const std::string& definitionId){return request("DELETE","/v1/connections/"+enc(connectionId)+"/custom-field-definitions/"+enc(definitionId)+"",json::object(),json{{"confirm",true}});}
 json testConnection(const std::string& connectionId){return request("POST","/v1/connections/"+enc(connectionId)+"/test",json::object(),json::object());}
 json resetMovedFile(const std::string& connectionId){return request("POST","/v1/connections/"+enc(connectionId)+"/reset-file",json::object(),json::object());}
 json getChangeFeedSettings(const std::string& connectionId){return request("GET","/v1/connections/"+enc(connectionId)+"/change-feed/settings");}
 json setChangeFeedEnabled(const std::string& connectionId,json params=json::object()){return request("PATCH","/v1/connections/"+enc(connectionId)+"/change-feed/settings",json::object(),params);}
 json listChanges(const std::string& connectionId,json params=json::object()){return request("GET","/v1/connections/"+enc(connectionId)+"/changes",params);}
 json getEnterpriseConfig(const std::string& organizationId){return request("GET","/v1/organizations/"+enc(organizationId)+"/enterprise");}
 json updateEnterpriseConfig(const std::string& organizationId,json params=json::object()){return request("PATCH","/v1/organizations/"+enc(organizationId)+"/enterprise",json::object(),params);}
 json getEnterprisePacket(const std::string& organizationId){return request("GET","/v1/organizations/"+enc(organizationId)+"/enterprise/packet");}
 json exportAuditLog(const std::string& organizationId,json params=json::object()){return request("GET","/v1/organizations/"+enc(organizationId)+"/audit-log/export",params);}
 std::string exportAuditLogCsv(const std::string& organizationId,json params=json::object()){return requestText("GET","/v1/organizations/"+enc(organizationId)+"/audit-log/export",params);}
 json updateMemberRole(const std::string& organizationId, const std::string& memberId,json params=json::object()){return request("PATCH","/v1/organizations/"+enc(organizationId)+"/members/"+enc(memberId)+"",json::object(),params);}
 json removeMember(const std::string& organizationId, const std::string& memberId){return request("DELETE","/v1/organizations/"+enc(organizationId)+"/members/"+enc(memberId)+"");}
 json listReports(const std::string& connectionId){return request("GET","/v1/connections/"+enc(connectionId)+"/reports");}
 json getReport(const std::string& connectionId, const std::string& reportType,json params=json::object()){return request("GET","/v1/connections/"+enc(connectionId)+"/reports/"+enc(reportType)+"",params);}
 std::string exportReportCsv(const std::string& connectionId, const std::string& reportType,json params=json::object()){return requestText("GET","/v1/connections/"+enc(connectionId)+"/reports/"+enc(reportType)+"",params);}
 json listInventoryQuantities(const std::string& connectionId,json params=json::object()){return request("GET","/v1/connections/"+enc(connectionId)+"/inventory/quantities",params);}
 json listInventorySites(const std::string& connectionId,json params=json::object()){return request("GET","/v1/connections/"+enc(connectionId)+"/inventory/sites",params);}
 json listInventoryAssemblies(const std::string& connectionId,json params=json::object()){return request("GET","/v1/connections/"+enc(connectionId)+"/inventory/assemblies",params);}
 json getInventoryAssembly(const std::string& connectionId, const std::string& assemblyId){return request("GET","/v1/connections/"+enc(connectionId)+"/inventory/assemblies/"+enc(assemblyId)+"");}
 json listAttachments(const std::string& connectionId,json params=json::object()){return request("GET","/v1/connections/"+enc(connectionId)+"/attachments",params);}
 json uploadAttachment(const std::string& connectionId,json params=json::object()){return request("POST","/v1/connections/"+enc(connectionId)+"/attachments",json::object(),params);}
 json getAttachment(const std::string& connectionId, const std::string& attachmentId){return request("GET","/v1/connections/"+enc(connectionId)+"/attachments/"+enc(attachmentId)+"");}
 json downloadAttachment(const std::string& connectionId, const std::string& attachmentId,json params=json::object()){return request("GET","/v1/connections/"+enc(connectionId)+"/attachments/"+enc(attachmentId)+"",params);}
 json deleteAttachment(const std::string& connectionId, const std::string& attachmentId){return request("DELETE","/v1/connections/"+enc(connectionId)+"/attachments/"+enc(attachmentId)+"",json::object(),json{{"confirm",true}});}
 json listInventoryAdjustments(const std::string& connectionId,json params=json::object()){return request("GET","/v1/connections/"+enc(connectionId)+"/inventory/adjustments",params);}
 json createInventoryAdjustment(const std::string& connectionId,json params=json::object()){return request("POST","/v1/connections/"+enc(connectionId)+"/inventory/adjustments",json::object(),params);}
 json listInventoryTransfers(const std::string& connectionId,json params=json::object()){return request("GET","/v1/connections/"+enc(connectionId)+"/inventory/transfers",params);}
 json createInventoryTransfer(const std::string& connectionId,json params=json::object()){return request("POST","/v1/connections/"+enc(connectionId)+"/inventory/transfers",json::object(),params);}
 json listInventoryBuilds(const std::string& connectionId,json params=json::object()){return request("GET","/v1/connections/"+enc(connectionId)+"/inventory/builds",params);}
 json createInventoryBuild(const std::string& connectionId,json params=json::object()){return request("POST","/v1/connections/"+enc(connectionId)+"/inventory/builds",json::object(),params);}
 json listInventorySerialLots(const std::string& connectionId,json params=json::object()){return request("GET","/v1/connections/"+enc(connectionId)+"/inventory/serial-lots",params);}
 json createWebhookEndpoint(json params=json::object()){return request("POST","/v1/webhook-endpoints",json::object(),params);}
 json listWebhookEndpoints(json params=json::object()){return request("GET","/v1/webhook-endpoints",params);}
 json getWebhookEndpoint(const std::string& endpointId){return request("GET","/v1/webhook-endpoints/"+enc(endpointId)+"");}
 json updateWebhookEndpoint(const std::string& endpointId,json params=json::object()){return request("PATCH","/v1/webhook-endpoints/"+enc(endpointId)+"",json::object(),params);}
 json deleteWebhookEndpoint(const std::string& endpointId){return request("DELETE","/v1/webhook-endpoints/"+enc(endpointId)+"");}
 json rotateWebhookSecret(const std::string& endpointId){return request("POST","/v1/webhook-endpoints/"+enc(endpointId)+"/rotate-secret",json::object(),json::object());}
 json sendWebhookTestEvent(const std::string& endpointId){return request("POST","/v1/webhook-endpoints/"+enc(endpointId)+"/test",json::object(),json::object());}
 json listWebhookDeliveries(json params=json::object()){return request("GET","/v1/webhook-deliveries",params);}
 json retryWebhookDelivery(const std::string& deliveryId){return request("POST","/v1/webhook-deliveries/"+enc(deliveryId)+"/retry",json::object(),json::object());}
 json replayWebhookDelivery(const std::string& deliveryId){return request("POST","/v1/webhook-deliveries/"+enc(deliveryId)+"/replay",json::object(),json::object());}
 json listWebhookEvents(json params=json::object()){return request("GET","/v1/webhook-events",params);}
 json seedSample(){return request("POST","/v1/sample/seed",json::object(),json::object());}
 json resetSample(){return request("POST","/v1/sample/reset",json::object(),json::object());}
 json exportSample(){return request("GET","/v1/sample/export");}
 json listSandboxFaults(){return request("GET","/v1/sample/faults");}
 json activateSandboxFault(const std::string& faultId){return request("POST","/v1/sample/faults/"+enc(faultId)+"/activate",json::object(),json::object());}
 json clearSandboxFault(){return request("POST","/v1/sample/faults/clear",json::object(),json::object());}
 json getPlayground(){return request("GET","/v1/sample/playground");}
 json runPlayground(json params=json::object()){return request("POST","/v1/sample/playground/run",json::object(),params);}
 json getStatus(){return request("GET","/v1/status");}
 json getStatusHistory(json params=json::object()){return request("GET","/v1/status/history",params);}
 json getStatusLatency(){return request("GET","/v1/status/latency");}
 json subscribeStatus(json params=json::object()){return request("POST","/v1/status/subscribe",json::object(),params);}
 json unsubscribeStatus(json params=json::object()){return request("POST","/v1/status/unsubscribe",json::object(),params);}
 json createApiKey(const std::string& connectionId,json params=json::object()){return request("POST","/v1/connections/"+enc(connectionId)+"/api-keys",json::object(),params);}
 json listApiKeys(const std::string& connectionId){return request("GET","/v1/connections/"+enc(connectionId)+"/api-keys");}
 json renameApiKey(const std::string& connectionId, const std::string& keyId,json params=json::object()){return request("PATCH","/v1/connections/"+enc(connectionId)+"/api-keys/"+enc(keyId)+"",json::object(),params);}
 json revokeApiKey(const std::string& connectionId, const std::string& keyId){return request("DELETE","/v1/connections/"+enc(connectionId)+"/api-keys/"+enc(keyId)+"");}
 json unifiedDispatch(json input){return request("POST","/v1/platform/dispatch",json::object(),input);}
 json previewPlatformDispatch(json input){return request("POST","/v1/platform/dispatch/preview",json::object(),input);}
 std::vector<json> listAllUnifiedDispatch(json input){
  input["operation"]="list"; std::vector<json> out;
  while(true){auto page=unifiedDispatch(input);auto data=page.value("data",json::array());
   for(auto& r:data)out.push_back(r);
   auto pg=page.value("pagination",json::object());
   if(!pg.value("hasMore",false)||data.empty()||pg.value("nextCursor",json()).is_null())break;
   input["cursor"]=pg["nextCursor"];}
  return out;
 }
 json createVaultSession(json input){return request("POST","/v1/platform/vault/sessions",json::object(),input);}
 json getVaultSession(const std::string& id){return request("GET","/v1/platform/vault/sessions/"+enc(id));}
 json revokeVaultSession(const std::string& id){return request("POST","/v1/platform/vault/sessions/"+enc(id)+"/revoke",json::object(),json::object());}
 json previewPlatformMapping(json record,json mappings){return request("POST","/v1/platform/mappings/preview",json::object(),json{{"record",record},{"mappings",mappings}});}
 json savePlatformMappings(json mappings){return request("PUT","/v1/platform/mappings",json::object(),json{{"mappings",mappings}});}
 json listPlatformScopes(){return request("GET","/v1/platform/scopes");}
 json savePlatformScopes(json scopes){return request("PUT","/v1/platform/scopes",json::object(),json{{"scopes",scopes}});}
 json listPlatformLogs(json params=json::object()){return request("GET","/v1/platform/logs",params);}
 std::string exportPlatformLogsCsv(int limit=-1){json q={{"format","csv"}}; if(limit>=0)q["limit"]=limit; return requestText("GET","/v1/platform/logs/export",q);}
};
inline bool verifyWebhookSignature(const std::string& secret,const std::string& rawBody,const std::string& header,long tolerance=300){
 if(secret.empty()||header.empty())return false;
 std::string ts,sig; size_t pos=0;
 while(pos<header.size()){auto comma=header.find(',',pos);auto piece=header.substr(pos,comma==std::string::npos?std::string::npos:comma-pos);
  auto eq=piece.find('='); if(eq!=std::string::npos){auto k=piece.substr(0,eq);auto v=piece.substr(eq+1);
   while(!k.empty()&&k.back()==' ')k.pop_back(); while(!v.empty()&&v.front()==' ')v.erase(v.begin());
   if(k=="t")ts=v; if(k=="v1")sig=v;}
  if(comma==std::string::npos)break; pos=comma+1;}
 if(ts.empty()||sig.size()!=64)return false;
 long t=std::stol(ts); long now=std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();
 if(std::labs(now-t)>tolerance)return false;
 unsigned char out[32]; unsigned int len=0; std::string msg=ts+"."+rawBody;
 HMAC(EVP_sha256(),secret.data(),(int)secret.size(),(unsigned char*)msg.data(),msg.size(),out,&len);
 char hex[65]; for(int i=0;i<32;i++)snprintf(hex+i*2,3,"%02x",out[i]);
 return sig==std::string(hex,64);
}
} // namespace deskline
