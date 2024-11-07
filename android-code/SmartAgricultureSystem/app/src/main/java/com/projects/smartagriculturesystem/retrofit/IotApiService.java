package com.projects.smartagriculturesystem.retrofit;

import com.projects.smartagriculturesystem.models.DataModifiedModel;
import com.projects.smartagriculturesystem.models.ResponseModel;

import retrofit2.Call;
import retrofit2.http.GET;
import retrofit2.http.Query;

public interface IotApiService {

   @GET("/api/get_values.php")
   Call<Integer> get_field(@Query("id") int id, @Query("field") int field);

   @GET("/api/get_values.php")
   Call<DataModifiedModel> get_fields(@Query("id") int id, @Query("os") String os);


   @GET("/api/set.php")
   Call<ResponseModel> set_fields(@Query("id") int id,
                                  @Query("field") int field,
                                  @Query("value") String value);
}
